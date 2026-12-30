#include "Play/Match.h"
#include <iostream>

namespace Volga::Play
{
struct TestBed
{
    static void Explode(Match& m,int i,Vec p){m.Explode(i,p,false);}
    static void RelayHit(Match& m,int team,int i,int value){m.HarmRelay(team,i,value,m.state.teams[team].wire.pos);}
    static void Process(Match& m){m.Parcel();}
    static void Service(Match& m){m.Services();}
};
}
using namespace Volga;
using namespace Volga::Play;

namespace
{
int checks=0,errors=0;
void Expect(bool ok,const char* name)
{
    ++checks;
    if(!ok){++errors;std::cerr<<"FAIL "<<name<<"\n";}
}
Arena Range()
{
    Works w;
    w.Mass({-21.75,0.,-.223},{64.5,68.,.446},StoneGrey);
    w.Mass({-10.,-8.,.586},{1.81,4.1,1.172},Brick);
    w.Mass({-10.,8.,1.9},{.41,5.42,3.8},Brick);
    w.Mass({-32.,-5.,2.2},{3.,3.,.32},Metal);
    w.Mass({-15.,21.,1.054},{5.,2.,.185},Iron);
    Arena field;
    field.Build(w);
    return field;
}
void RifleGrip()
{
    // Project every palm into the gun's local frame. The support hand
    // may slide, while the firing hand stays behind the magazine.
    for(int seat=0;seat<Players;++seat)
    {
        bool contact=true,bones=true,behind=true;
        double farthest=0.,shortest=1.;
        for(double h:{FullHeight,LowHeight})
        for(double pitch:{-.47,-.127,0.,.29})
        for(double aim:{0.,.5,1.})
        {
            Man p;
            p.yaw=2.305;
            p.height=h;p.pitch=pitch;p.aim=aim;
            const auto skeleton=Pose(p,seat);
            const auto direction=Unit(skeleton.barrel-skeleton.rifle);
            const Vec left=skeleton.hand[0]-skeleton.rifle;
            const double along=left.Dot(direction);
            const double dist=(left-direction*along).Length();
            farthest=std::max(farthest,dist);shortest=std::min(shortest,along);
            const double limit=seat==MP40?.143:.095;
            contact&=along>=.272 && dist<=limit;
            const auto trigger=skeleton.hand[1]-skeleton.rifle;
            behind&=trigger.Dot(direction)<.194 && trigger.Dot(direction)>.093;
            for(int i=0;i<2;++i)
            {
                bones&=std::abs((skeleton.shoulder[i]-skeleton.elbow[i]).Length()-.305)<.0001;
                bones&=std::abs((skeleton.elbow[i]-skeleton.hand[i]).Length()-.264)<.0001;
            }
        }
        if(!contact)std::cerr<<"slot "<<seat<<" support max radius "<<farthest<<" min distance "<<shortest<<"\n";
        Expect(contact,"support palm under bore in standing, crouched and aimed poses");
        Expect(bones,"two-bone hand reach keeps both sleeve lengths");
        Expect(behind,"trigger hand behind the feed");
    }
}
void Movement(const Arena& field)
{
    Man p;
    Equip(p,2);
    Input c;
    auto run=[&](int n){
        for(int i=0;i<n;++i){Prepare(p,2,c);Locomotion(p,2,field,c,false);c.tap=0;}
    };
    p.pos={-12.,-8.,0.};
    c.forward=1.;
    c.tap=JumpPress;
    run(7);
    Expect(p.Climbing() && !p.grounded,"mount finds the top of a waist-high obstacle");
    run(34); c.forward=0.;run(1);
    Expect(!p.Climbing() && p.grounded && std::abs(p.pos.z-1.18)<.033,"vault lands on the crate");
    p.pos={-12.,8.,0.};
    c.tap=JumpPress;c.forward=1.;run(7);
    Expect(!p.Climbing() && !p.grounded && p.pos.z>.18,"tall wall allows a jump but no vault");
    run(48);
    Expect(p.grounded && p.pos.x< -10.41 && std::abs(p.pos.z)<.001,"wall stops sprint and jump");
    c.tap=ToggleProne;run(32);
    Expect(p.Down() && p.Eyes()<.4 && p.Eye().x< -10.255,"prone view stays behind the wall");
    c.tap=ToggleLow;c.forward=0.;run(26);
    Expect(p.Low() && !p.Down() && p.Eyes()>1.,"crouch from prone");
    c.held=Sprint;c.forward=-1.;run(20);
    Expect(!p.Low() && p.height>1.7 && !p.running,"shift rises but never sprints backwards");
    p.pos={-21.,0.,0.};c.forward=1.;run(35);
    Expect(p.running && p.velocity.x>4.3,"forward sprint");
    c.held=AimIn|Sprint;c.forward=0.;run(26);
    Expect(!p.running && p.aim>.99 && p.steady,"shift steadies instead of sprinting when aiming");
    const auto a=Sight(p,2,47);
    p.steady=false;
    Expect(std::abs(a.yaw-p.yaw)<.31*std::abs(Sight(p,2,47).yaw-p.yaw),"steadied sight reduces oscillation");
    run(170);
    Expect(!p.steady && p.breath<.05,"breath limited");
    c.held=0;run(91);Expect(p.breath>.31,"breath recovers");
    p.pos={-15.,21.,0.};p.height=FlatHeight;p.flat=true;
    c.tap=ToggleProne;run(51);
    Expect(p.Down() && p.height<.54,"cannot stand into a low ceiling");
    p.pos={-21.,0.,0.};run(41);
    Expect(!p.Down() && p.height>1.6,"standing clearance returns");
    c.held=LeanRight;run(11);
    Expect(p.Eye().y>p.pos.y+.3,"lean changes actual eye");
    p.pos=field.Info().Home(1)-East*7.2;
    p.velocity={};c.held=Sprint;c.yaw=Pi*.5;c.forward=1.;run(51);
    Expect((p.pos-field.Info().Home(1)).FlatSq()>=Square(HomeRadius),"enemy bunker cannot be entered");
}
bool KindIn(const Match& match,Kind type)
{
    return std::any_of(match.events.begin(),match.events.end(),[&](const auto& e){return e.what==type;});
}
void Fighting(const Arena& field)
{
    Match m(field);m.Begin(11,63,0.);
    auto& state=m.state;
    auto& rifle=state.men[2];
    auto& foe=state.men[1];
    Orders o;
    o[2].tap=FirePress;m.Advance(o);
    Expect(rifle.ammo[0]==5 && KindIn(m,Kind::Denied),"no firing from a protected spawn");
    rifle.pos={-21.,4.,0.};foe.pos={-14.,4.,0.};
    foe.yaw=Pi;o[1].yaw=Pi;
    rifle.aim=1.;rifle.protection=foe.protection=0.;
    auto head=Pose(foe,1).head;
    o[2].pitch=(head-rifle.Eye()).Elevation();
    o[2].held=AimIn|Sprint;
    m.Advance(o);
    Expect(KindIn(m,Kind::Fired)&&KindIn(m,Kind::Knockout)&&!foe.Alive(),"aimed bolt-action head hit");
    Expect(!m.events.empty()&&std::any_of(m.events.begin(),m.events.end(),[](Event e){return e.what==Kind::Hit&&e.detail==Helmet;}),
        "head wound is a head event");
    Expect(state.stats[2].kills==1 && state.stats[1].deaths==1,"one kill credit");
    m.Advance(o);Expect(rifle.ammo[0]==4,"bolt delay");
    o={};
    for(int j=0;j<498;++j)m.Advance(o);
    Expect(!foe.Alive() && foe.knocked>ReturnTime && foe.knocked<ReturnTime+.05,"ten-second first person interval");
    for(int j=0;j<3;++j)m.Advance(o);
    Expect(!foe.Alive()&&foe.knocked<ReturnTime && foe.knocked>2.8,"reinforcement delay starts at ten seconds");
    for(int j=0;j<151;++j)m.Advance(o);
    Expect(foe.Alive()&&foe.spawn==2&&foe.protection>3.,"respawn under five additional seconds");
    o[2].tap=LoadPress;m.Advance(o);o[2].tap=0;
    Expect(rifle.load>2.53 && rifle.ammo[0]==4,"reload takes time");
    for(int j=0;j<136;++j)m.Advance(o);
    Expect(rifle.ammo[0]==5 && rifle.reserve[0]==44,"reload conserves spare ammunition");
    for(int kit:{Secondary,Bomb,Primary})
    {
        o[2].tap=NextKit;m.Advance(o);
        Expect(rifle.kit==kit,"wheel and middle click cycle in order");
    }
    o[2].tap=PreviousKit;m.Advance(o);o={};
    Expect(rifle.kit==Bomb,"reverse cycle to a grenade");
    for(int j=0;j<17;++j)m.Advance(o);
    o[2].held=ShortLob;
    for(int j=0;j<170;++j)m.Advance(o);
    Expect(rifle.throwing && rifle.ammo[2]==2 && state.charges[0].time==0.,"no fuse until release");
    o[2].held=0;o[2].tap=ReleaseThrow;m.Advance(o);
    Expect(KindIn(m,Kind::Thrown)&&state.charges[0].velocity.Length()<9. && rifle.ammo[2]==1,"underarm release");
    o={};bool bounce=false,explode=false;
    for(int j=0;j<159;++j){m.Advance(o);bounce|=KindIn(m,Kind::Bounce);explode|=KindIn(m,Kind::Explosion);}
    Expect(bounce&&explode,"grenade bounces then detonates");
    m.Begin(46,63,0.);foe.pos={-8.94,8.,0.};foe.protection=0.;
    TestBed::Explode(m,2,{-11.24,8.,.21});
    Expect(foe.hp==100,"masonry screens grenade");
    TestBed::Explode(m,2,{-8.64,8.,.19});
    Expect(!foe.Alive()&&KindIn(m,Kind::Knockout) && m.events.back().extra==15,"exposed close explosion carries separation mask");
    TestBed::Explode(m,2,{-8.64,8.,.19});
    Expect(state.stats[2].kills==1,"blast cannot score twice");
    m.Begin(47,63,0.);auto& lead=state.men[0];lead.pos={-22.,4.,0.};
    foe.pos={-16.,4.,0.};foe.protection=0.;
    o[0].tap=BringSidearm;m.Advance(o);o[0].tap=0;
    for(int k=0;k<18;++k)m.Advance(o);
    o[0].tap=FirePress;o[0].pitch=-.077;
    m.Advance(o);
    Expect(foe.hp<100 && foe.hp>=60 && KindIn(m,Kind::Hit),"nonfatal sidearm wound has impact feedback");
    o={};o[1].held=Dress;
    for(int k=0;k<158;++k)m.Advance(o);
    Expect(!foe.dressing && foe.hp==100,"field dressing heals once");
    for(int j=0;j<Players;++j)
    {
        Man man;Equip(man,j);
        for(int k=0;k<2;++k)
        {
            man.kit=k;
            Expect(man.ammo[k]==Weapons[Gun(j,k)].clip,"kit supplied");
            Input click;click.tap=FirePress;
            Expect(PeekShot(man,j,click),"kit can fire");
            Kick(man,j,0);
            Expect(!PeekShot(man,j,click)&&man.ammo[k]+1==Weapons[Gun(j,k)].clip,"rate limit");
            man.cooldown=0.;
        }
    }
}
void Timing(const Arena& field)
{
    Match m(field);
    m.Begin(63,63,0.);
    auto& p=m.state.men[2];
    p.pos={-19.5,0.,0.};p.protection=0.;
    Orders o{};
    const auto one=[&](uint16_t edge=0)
    {
        o[2].tap=edge;
        m.Advance(o);
    };
    const auto wait=[&](int ticks){for(int n=0;n<ticks;++n)one();};
    o[2].held=Sprint;
    o[2].forward=1.;
    wait(6);
    Expect(p.running,"short sprint");
    one(FirePress);
    Expect(p.ammo[0]==4&&!p.running,"quick tap breaks sprint before firing");
    o={};
    one(LoadPress);
    wait(7);
    Expect(p.load>2.29,"reload just after bolt shot was accepted");
    wait(127);
    one(FirePress);
    wait(10);
    Expect(p.ammo[0]==4&&p.lastShot<.23,"shot on the final reload frames fires once");
    one(FirePress);
    wait(58);
    Expect(p.ammo[0]==4,"no deferred shot after long bolt lock");
    one(FirePress);
    wait(47);
    one(FirePress);
    wait(7);
    Expect(p.ammo[0]==2 && p.lastShot<.13,"tap near end of bolt cycle fires once");
    wait(46);
    one(FirePress);
    one(BringSidearm);
    wait(20);
    Expect(p.ammo[1]==8,"switching cancels a pending tap");
    m.Begin(77,63,0.);
    p.pos={-21.,3.,0.};
    p.kit=Bomb;
    o[2].held=ShortLob;
    one(FirePress|ReleaseThrow);
    const auto tap=m.state.charges[0].velocity;
    Expect(p.ammo[2]==1 && tap.Length()<6.,"quick underhand tap never becomes a long throw");
    auto thrower=p;
    thrower.arm=FullThrow;
    const auto shortFull=Prime(thrower,2,1);
    thrower.underhand=false;
    const auto longFull=Prime(thrower,2,1);
    thrower.arm=0.;
    Expect(tap.Length()+1.5<shortFull.velocity.Length(),"holding builds toss strength");
    Expect(Prime(thrower,2,1).velocity.Length()+3.<longFull.velocity.Length() &&
        longFull.velocity.Length()>15.,"full throw retains the long arc");
    m.Begin(76,63,0.);
    p.change=.076;one(FirePress);
    p.pos={-21.,3.,0.};wait(15);
    Expect(p.ammo[0]==5,"no shelter fire carried beyond the exit");
}
void Dispatch(const Arena& field)
{
    Match m(field);m.Begin(51,63,0.);
    auto& state=m.state;
    auto& p=state.men[0];
    auto& t=state.teams[0];
    Orders o;
    p.pos={-18.,3.,0.};
    o[0].tap=RelayPress;
    m.Advance(o);
    Expect(t.wire.Exists()&&t.wire.uses==3,"wire cache built by squad lead");
    Vec remoteSpot;
    Expect(!RelayPad(field,state,0,remoteSpot),"exposed relay blocked by distant sightlines");
    for(int j=1;j<Players;j+=2)state.men[j].pos={-46.+j,-28.,0.};
    auto& runner=state.men[4];
    runner.hp=0;runner.knocked=.011;
    o={};m.Advance(o);
    Expect(runner.Alive()&&(runner.pos-t.wire.pos).Length()<1.5&&t.wire.uses==2,"unwatched forward deployment");
    auto& enemy=state.men[3];enemy.pos=t.wire.pos+East*5.;
    runner.hp=0;runner.knocked=.011;
    m.Advance(o);
    Expect(runner.Alive()&&state.InHome(4)&&t.wire.uses==2,"contested relay falls back to shelter");
    TestBed::RelayHit(m,0,1,57);Expect(t.wire.Exists(),"relay can take a hit");
    TestBed::RelayHit(m,0,1,57);Expect(!t.wire.Exists()&&t.wire.lock>26.,"relay destructible");
    t.bank=100;p.pos={-20.,0.,0.};
    o[0].tap=BringBarrage;o[0].pitch=-.128;m.Advance(o);o[0].tap=0;
    for(int k=0;k<7;++k)m.Advance(o);
    Vec preview;
    Expect(SupportTarget(field,state,0,preview)==Refusal::Accepted && t.bank==100 && !t.mortarSpent,"preview checks support without spending it");
    auto probe=state;
    probe.men[0].pitch=-1.;
    Expect(SupportTarget(field,probe,0,preview)==Refusal::TooClose,"preview flags dangerously close strike");
    probe=state;
    probe.men[0].pos=field.Info().Home(0);
    Expect(SupportTarget(field,probe,0,preview)==Refusal::Restricted,"preview blocks base use");
    probe=state;
    probe.teams[0].bank=40;
    Expect(SupportTarget(field,probe,0,preview)==Refusal::NoSupply,"preview respects supply cost");
    SupportTarget(field,state,0,preview);
    o[0].tap=FirePress;m.Advance(o);o[0].tap=0;
    Expect((t.call.target-preview).Sq()<.11,"sight and server agree on support landing");
    Expect(t.call.delay>5.5 && t.mortarSpent && t.bank==10,"mortar warns before impact and spends shared supply");
    int pops=0;
    for(int k=0;k<357;++k){m.Advance(o);pops+=KindIn(m,Kind::Explosion);}
    Expect(pops==3,"one short three-round barrage");
    t.bank=100;t.call.cool=0.;p.kit=BarrageCall;o[0].tap=FirePress;o[0].pitch=-.128;m.Advance(o);
    Expect(KindIn(m,Kind::Denied)&&t.bank==100,"only one barrage per squad");
    p.kit=SmokeCall;m.Advance(o);o={};
    for(int k=0;k<132;++k)m.Advance(o);
    Expect(t.bank==65&&Obscured({-19.,0.,1.},{-2.,0.,1.},state),"smoke interrupts bot visibility");
    o[0].tap=MarkPress;o[0].pitch=-.174;m.Advance(o);
    Expect(t.ping.duration>7.92&&t.ping.author==0&&KindIn(m,Kind::Mark),"ping shared with squad");
    m.Begin(52,63,0.);
    const int first=state.parcel;
    p.pos=state.bag;
    TestBed::Process(m);Expect(state.carrier==0,"take the case");
    p.protection=0.;
    TestBed::Explode(m,3,p.pos+Up*.2);
    Expect(state.carrier<0 && !p.Alive() && KindIn(m,Kind::Drop),"case released on death");
    auto& c=state.men[2];
    for(int goal=1;goal<=3;++goal)
    {
        c.pos=state.bag;state.refresh=0.;
        TestBed::Process(m);
        Expect(state.carrier==2,"case can be recovered");
        c.pos=field.Info().Desk(0);
        TestBed::Process(m);
        Expect(t.score==goal && state.carrier<0,"file at the right desk");
        if(goal==1)Expect(state.parcel!=first && state.refresh>0.,"rotating neutral position");
    }
    Expect(state.phase==Victory && state.winner==0,"first to three wins");
    m.Begin(99,63,0.);
    state.clock=.011;m.Advance({});
    Expect(state.phase==Overtime,"tied rounds enter overtime");
    state.clock=.011;m.Advance({});
    Expect(state.phase==Victory&&state.winner==-1,"time limit ends stalemate");
}
}
int Rules()
{
    auto stage=Range();
    RifleGrip();Movement(stage);Fighting(stage);Timing(stage);Dispatch(stage);
    std::cout<<"rules total="<<checks<<" failed="<<errors<<"\n";
    return errors?1:0;
}
