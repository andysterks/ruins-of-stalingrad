#include "Play/Match.h"
#include <iostream>

using namespace Volga;
using namespace Volga::Play;

namespace
{
constexpr int Trials=192,Timeout=6*TickRate;
constexpr int Millis(int ticks){return ticks*1000/TickRate;}
int failures=0;
void Check(bool pass,const char* message)
{
    if(!pass){std::cerr<<"FAIL "<<message<<"\n";++failures;}
}

// Hold a sightline constant so navigation never changes the viewing angle.
// The same observer, geometry, controller and weapon rules serve every run.
struct Lane
{
    const Arena& field;
    Round game;
    Brain guard;
    Man& observer=game.men[Kar98];
    Man& target=game.men[Mosin];
    Lane(const Arena& map,int seed,double distance,double lane=0.):field(map)
    {
        for(auto& p:game.men)p.hp=0;
        observer.hp=target.hp=100;
        observer.pos={-42.,lane,0.};
        target.pos=observer.pos+Vec{distance,0.,0.};
        target.yaw=Pi;
        Equip(observer,Kar98);
        guard.Reset(uint32_t(seed+1)*75931u,Kar98);
        guard.patience=0.;
        guard.decision=guard.spare=90.;
        guard.goal=observer.pos+Vec{6.,0.,0.};
    }
    bool Step()
    {
        ++game.tick;
        guard.last={}; // This observer has no walking orders to get stuck on.
        const auto action=guard.Decide(Kar98,game,field);
        observer.yaw=action.yaw;
        observer.pitch=action.pitch;
        Prepare(observer,Kar98,action);
        target.lastShot+=TickTime;
        return PeekShot(observer,Kar98,action);
    }
    void Settle(int ticks)
    {
        for(int j=0;j<ticks;++j)Step();
        observer.fireGrace=0;
    }
};
struct Sample
{
    std::array<int,Trials> noticed{},fired{};
    int within=0;
    int Median() const {return noticed[Trials/2];}
    int Shot() const {return fired[Trials/2];}
};
enum Cue { Still, Running, Low, Flat, Fired, Slit, Edge, Return };
Sample Measure(const Arena& map,const char* name,double distance,Cue cue=Still)
{
    Sample out;
    for(int seed=0;seed<Trials;++seed)
    {
        Lane lane(map,seed,distance,cue==Slit?10.:0.);
        auto& foe=lane.target;
        if(cue==Running){foe.velocity={-4.3,0.,0.};foe.running=true;}
        if(cue==Low){foe.stance=Crouched;foe.height=LowHeight;}
        if(cue==Flat){foe.stance=Prone;foe.height=FlatHeight;}
        if(cue==Fired)foe.lastShot=0.;
        if(cue==Edge)foe.pos=lane.observer.pos+Direction(53.*Deg)*distance;
        if(cue==Return)
        {
            lane.Settle(76);
            lane.game.clouds[0]={(lane.observer.pos+foe.pos)*.5,8.};
            lane.Settle(30);
            lane.game.clouds[0]={};
        }
        int notice=Timeout,fire=Timeout;
        for(int t=1;t<=Timeout;++t)
        {
            if(cue==Running)foe.pos+=foe.velocity*TickTime;
            const bool shot=lane.Step();
            if(lane.guard.visible && notice==Timeout)notice=t;
            if(shot){fire=t;break;}
        }
        out.noticed[seed]=notice;
        out.fired[seed]=fire;
        out.within+=notice<=TickRate/2;
    }
    std::sort(out.noticed.begin(),out.noticed.end());
    std::sort(out.fired.begin(),out.fired.end());
    std::cout<<name<<" seen<=500ms "<<out.within<<"/"<<Trials<<" notice ms p10/50/90 "
        <<Millis(out.noticed[Trials/10])<<"/"<<Millis(out.Median())<<"/"<<Millis(out.noticed[Trials*9/10])
        <<" shot ms p50 "<<Millis(out.Shot())<<"\n";
    return out;
}

// Drive a real round with one advancing bot and an idle player slot. This
// includes getting moving, sight, trigger, shot events, collision and damage.
struct Exchange {int firstSecond=0,hit=0,shot=0;};
Exchange PlayerLane(const Arena& map,int bot,double distance)
{
    Match round(map);
    Exchange result;
    const int player=bot^1;
    for(int seed=0;seed<Trials;++seed)
    {
        round.Begin(uint32_t(seed+1)*75931u,((1<<Players)-1)^(1<<bot),0.);
        auto& state=round.state;
        for(int j=0;j<Players;++j)if(j!=bot && j!=player)
        {
            state.men[j].hp=0;
            state.men[j].knocked=8.;
        }
        auto& me=state.men[player];
        auto& observer=state.men[bot];
        observer.pos={-42.,0.,0.};
        observer.yaw=0.;
        me.pos=observer.pos+Vec{distance,0.,0.};
        me.yaw=Pi;
        me.protection=observer.protection=0.;
        state.bag={7.,0.,0.};
        Orders input;
        input[player].yaw=Pi;
        bool fired=false;
        for(int t=1;t<=3*TickRate && me.Alive();++t)
        {
            round.Advance(input);
            for(const auto& e:round.events) if(!fired && e.what==Kind::Fired && e.from==bot)
            {
                fired=true;
                result.firstSecond+=t<=TickRate;
                ++result.shot;
            }
        }
        result.hit+=me.hp<100;
    }
    std::cout<<"Rifle slot "<<bot<<" at "<<distance<<"m first second "<<result.firstSecond
        <<" fired by 3s "<<result.shot<<" damaged player "<<result.hit<<" of "<<Trials<<"\n";
    return result;
}

// Keep the same open lane, sightline and seeds. Real MP 40 rounds either
// pass beside the bot or hit its lower body during an opening engagement.
// Count actual gunfire and hit regions, including trades in the same tick.
enum class Pressure { Clear, Passing, Wounded };
struct ReturnFire
{
    int ready=0,bursts=0,hurt=0,heads=0,fired=0,fast=0,early=0,earlyHits=0,fastHeads=0;
    std::array<int,Trials> first{};
};
ReturnFire Duel(const Arena& map,int bot,double distance,Pressure mode)
{
    ReturnFire out;
    Match m(map);
    for(int seed=0;seed<Trials;++seed)
    {
        m.Begin(uint32_t(seed+1)*75931u,63^(1<<bot),0.);
        auto& state=m.state;
        for(int seat=1;seat<Players;++seat)if(seat!=bot)
        {
            state.men[seat].hp=0;
            state.men[seat].knocked=10.;
        }
        auto& soldier=state.men[0];
        auto& target=state.men[bot];
        target.pos={-42.,0.,0.};target.yaw=0.;
        soldier.pos=target.pos+Vec{distance,0.,0.};
        soldier.yaw=Pi;
        soldier.protection=target.protection=0.;
        state.bag={6.,0.,0.};
        int count=0,lastHit=-100,first=Timeout;
        bool quick=false,earlyHit=false,head=false;
        for(int t=1;t<=3*TickRate && soldier.Alive() && target.Alive();++t)
        {
            Orders input{};
            auto& action=input[0];
            const auto aim=mode==Pressure::Passing?target.Eye()+Vec{0.,.66,0.}:
                target.pos+Up*(target.height*.32);
            const Vec delta=aim-soldier.Eye();
            const auto sight=Sight(soldier,0,state.tick);
            action.yaw=Wrap(delta.Heading()+Wrap(soldier.yaw-sight.yaw));
            action.pitch=delta.Elevation()+soldier.pitch-sight.pitch;
            action.held=AimIn;
            if(t==20)out.ready+=m.Thinking(bot).visible;
            if(mode!=Pressure::Clear && t>=20 && t<40)action.held|=HoldTrigger;
            m.Advance(input);
            for(const auto& e:m.events)
            {
                if(e.what==Kind::Hit && e.from==0 && e.to==bot){++count;lastHit=t;}
                if(e.what==Kind::Fired && e.from==bot)
                {
                    first=std::min(first,t);
                    if(t>lastHit && t-lastHit<=12)quick=true;
                }
                if(e.what==Kind::Hit && e.to==0 && e.from==bot)
                {
                    head|=e.detail==Helmet;
                    earlyHit|=t<=TickRate;
                    out.fastHeads+=e.detail==Helmet && t<=TickRate;
                }
            }
        }
        out.bursts+=count>=3;out.fast+=quick;
        out.fired+=first<Timeout;out.early+=first<=TickRate;
        out.hurt+=soldier.hp<100;out.heads+=head;out.earlyHits+=earlyHit;
        out.first[seed]=first;
    }
    std::sort(out.first.begin(),out.first.end());
    std::cout<<"Duel bot "<<bot<<" "<<distance<<"m "<<(mode==Pressure::Passing?"near":mode==Pressure::Wounded?"hurt":"calm")
        <<" tracking "<<out.ready<<" 3+ hits "<<out.bursts<<" shot ms "<<Millis(out.first[Trials/2])
        <<" fired1 "<<out.early<<" hit1 "<<out.earlyHits<<" head1 "<<out.fastHeads<<" traded240 "<<out.fast
        <<" fired3 "<<out.fired<<" hit3 "<<out.hurt<<" head3 "<<out.heads<<" of "<<Trials<<"\n";
    return out;
}
void BrokenSightlines(const Arena& map)
{
    Lane side(map,267,20.);
    side.target.pos=side.observer.pos+Direction(53.*Deg)*20.;
    side.Settle(20);
    Check(!side.guard.visible && !side.guard.last.Down(AimIn) && std::abs(side.observer.yaw)<.001,
        "no turn or aim during a brief peripheral glimpse");
    side.Settle(65);
    Check(side.guard.visible && side.observer.yaw>.65,"turn to investigate sustained peripheral exposure");

    Lane flank(map,308,20.);
    flank.Settle(76);
    Check(flank.guard.visible,"establish a contact before a flank");
    const Vec remembered=flank.guard.seen;
    flank.target.pos={-50.,0.,0.};
    flank.Settle(18);
    Check(!flank.guard.visible && flank.guard.memory>0. && (flank.guard.seen-remembered).Sq()<1.e-6 &&
        std::abs(flank.observer.yaw)<.03,"a familiar opponent behind you cannot be tracked by sight");

    Lane smoke(map,658,20.);
    smoke.Settle(76);
    const Vec window=smoke.guard.seen;
    smoke.game.clouds[0]={{-32.,0.,0.},8.};
    smoke.target.pos.y=2.8;
    smoke.Settle(12);
    bool shooting=false;
    for(int j=0;j<32;++j)shooting|=smoke.Step();
    Check(!shooting && !smoke.guard.visible && smoke.guard.memory>0. && (smoke.guard.seen-window).Sq()<1.e-6,
        "remember the window without shooting or following movement through smoke");

    Lane wall(map,456,40.,-10.);
    wall.observer.yaw=-.79;
    wall.guard.goal=wall.observer.pos+Direction(wall.observer.yaw)*5.;
    wall.guard.Hear(wall.target.pos,Mosin,Kar98,wall.game,54.);
    wall.Settle(5);
    Check(std::abs(wall.observer.yaw+.79)<.001,"hearing a shot takes time to act on");
    wall.Settle(27);
    Check(std::abs(wall.observer.yaw)<.22,"look toward a report behind a wall");
    bool reacted=false;
    for(int j=0;j<110;++j)reacted|=wall.Step() || wall.guard.visible;
    Check(!reacted && wall.guard.memory<=0. && wall.guard.quarry<0,
        "sound alone cannot identify or engage a hidden opponent");

    Lane broken(map,643,40.);
    // An uninterrupted 1.68 s view is long enough to acquire this target.
    // Each of the isolated 0.84 s glimpses must be too short on its own.
    Lane uninterrupted(map,643,40.);
    uninterrupted.Settle(84);
    Check(uninterrupted.guard.visible,"a sustained look can pick out the distant player");
    broken.Settle(42);
    Check(!broken.guard.visible,"a brief glimpse does not identify the distant player");
    broken.game.clouds[0]={{-22.,0.,0.},8.};
    broken.Settle(16);
    broken.game.clouds[0]={};
    broken.Settle(42);
    Check(!broken.guard.visible && broken.guard.memory<=0.,"losing sight interrupts recognition");
    ++broken.target.spawn;
    broken.Settle(42);
    Check(!broken.guard.visible && broken.guard.memory<=0.,"a new life must be noticed independently");
}
}

int Contacts()
{
    Works w;
    w.Mass({-21.75,0.,-.223},{64.5,68.,.446},StoneGrey);
    w.Mass({-14.,10.,.74},{.6,4.,1.48},Brick);
    w.Mass({-14.,-10.,1.57},{.6,4.,3.14},Brick);
    Arena map;
    map.Build(w);
    const auto near=Measure(map,"5m still",5.);
    const auto middle=Measure(map,"20m still",20.);
    const auto far=Measure(map,"40m still",40.);
    const auto longLane=Measure(map,"50m still",50.);
    const auto rush=Measure(map,"40m sprint",40.,Running);
    const auto low=Measure(map,"40m crouch",40.,Low);
    const auto flat=Measure(map,"40m prone",40.,Flat);
    const auto slit=Measure(map,"40m head only",40.,Slit);
    const auto loud=Measure(map,"40m recent shot",40.,Fired);
    const auto side=Measure(map,"20m peripheral",20.,Edge);
    const auto peek=Measure(map,"20m same doorway",20.,Return);
    Check(near.Shot()>=15 && near.Shot()<=40,"dangerous in close quarters");
    Check(near.Median()<middle.Median() && middle.Median()<far.Median() && far.Median()<longLane.Median(),"distance delays recognition");
    Check(far.within<Trials/8 && far.Shot()>=near.Shot()+25,"distant still silhouettes give time to move");
    Check(near.within>Trials*9/10 && longLane.Shot()<Timeout,"sustained open exposure is dangerous");
    Check(rush.Median()<far.Median() && loud.Median()<far.Median(),"motion and a visible shot attract attention");
    Check(low.Median()>far.Median() && flat.Median()>low.Median(),"low silhouettes are harder to notice");
    Check(slit.Median()>far.Median() && slit.Median()<Timeout,"limited exposure slows recognition");
    Check(side.Median()>middle.Median(),"peripheral contact needs more time");
    Check(peek.Shot()>=7 && peek.Shot()<middle.Shot(),"watch a known doorway without instant fire");
    BrokenSightlines(map);
    for(int bot:{1,3,5})for(double range:{7.,16.})
    {
        const auto calm=Duel(map,bot,range,Pressure::Clear);
        const auto nearMiss=Duel(map,bot,range,Pressure::Passing);
        const auto wounded=Duel(map,bot,range,Pressure::Wounded);
        Check(wounded.bursts>Trials/5,"MP 40 burst really struck three or more times");
        Check(!wounded.fast,"a fresh hit must interrupt the bot's trigger");
        for(const auto* hit:{&nearMiss,&wounded})
        {
            Check(hit->first[Trials/2]>calm.first[Trials/2]+8,"pressure delays effective return fire");
            Check(hit->earlyHits<calm.earlyHits && hit->fastHeads<Trials/16,"no snap headshots through suppression");
            Check(hit->fired>Trials*3/4 && hit->hurt>Trials/2,"the bot can recover and punish a stationary attacker");
        }
        Check(calm.heads<Trials/3 && wounded.heads<Trials/3,"sustained bursts settle on the torso");
    }
    for(int bot:{Kar98,Mosin})
    {
        const auto close=PlayerLane(map,bot,6.);
        const auto street=PlayerLane(map,bot,40.);
        Check(close.firstSecond>Trials*3/4 && close.hit>Trials/2,"both riflemen remain effective nearby");
        Check(street.firstSecond<Trials/10 && street.shot>Trials*3/4 && street.hit>0,
            "both teams give distant player slots time to react, then fire");
    }
    std::cout<<"Contact failures="<<failures<<" (timeout "<<Millis(Timeout)<<" ms)\n";
    return failures?1:0;
}
