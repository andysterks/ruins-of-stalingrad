#include "Play/HouseTrial.h"

namespace Volga::Play
{
using namespace Volga::Breakage;

void Occupation::Sample(const Round& state)
{
    bodies[0]=bodies[1]=0;
    for(int i=0;i<Players;++i)
    {
        const Man& p=state.men[i];
        if(p.Alive()&&p.grounded&&!p.Climbing()&&Inside(goal,p.pos))++bodies[Team(i)];
    }
    if(bodies[0]==bodies[1])
    {
        ticks=std::max(0,ticks-1);
        if(!ticks)taking=-1;
        return;
    }
    const int team=bodies[0]>bodies[1]?0:1;
    if(taking!=team || team==owner)ticks=0;
    if(team==owner){taking=-1;return;}
    taking=team;
    if(++ticks>=Hold){owner=team;taking=-1;ticks=0;}
}
void HouseTrial::Begin(Match& match,uint32_t roundSeed,bool combat,int life)
{
    *this=HouseTrial{};
    seed=roundSeed?roundSeed:1u;
    structures=Structures(seed);
    house.goal=DrawHouse(seed);
    live=combat;
    match.Begin(seed,live?1:(1<<Players)-1,0.);
    match.state.refresh=1.; // The courier and his map marker are absent.
    match.state.bag=Orient(house.goal,{0.,-17.88,0.});
    for(int i=0;i<Players;++i)
    {
        match.state.men[i].spawn+=life;
        Deploy(match,i);
    }
}
void HouseTrial::Deploy(Match& match,int i) const
{
    auto& p=match.state.men[i];
    if(live)
    {
        if((p.pos-match.field.Info().Home(Team(i))).FlatSq()>Square(6.))return; // working relay
        p.pos=Block(Tenements,true).Home(Team(i))+East*((Class(i)-1)*1.37);
        p.yaw=(match.state.bag-p.pos).Heading();
        p.protection=2.75;
    }
    else
    {
        constexpr Vec posts[]={{5.49,-2.,0.},{4.956,-13.33,Height},{-7.3,13.58,Height},
            {-4.94,-13.67,0.},{-12.3,14.,.0},{10.16,-17.63,Height}};
        p.pos=posts[i];
        p.yaw=i?((Team(i)?1.:-1.)*Pi*.5):-Pi*.5;
        p.pitch=i==0?.143:0.;
        p.protection=0.;
        const House h=SideOf(p.pos);
        if(i && structures[h].lost && OnFront(h,p.pos))
            p.pos=Orient(h,{-14.+4.24*i,-17.71,0.});
    }
    Vec place=p.pos;
    if(match.field.floor.CanStand(place,FullHeight,.5))p.pos=place;
    else
    {
        const int id=match.field.walk.Find(p.pos,3.,match.field.walk.Largest);
        if(id>=0)p.pos=match.field.walk.nodes[id].p;
    }
}
Input HouseTrial::Order(Match& match,int i) const
{
    auto& brain=match.crew[i];
    const auto& me=match.state.men[i];
    const double side=Team(i)?1.:-1.;
    const double flank=Class(i)==Leader?-1.:Class(i)==Rifle?1.:.0;
    const double toward=house.goal==West17?-1.:1.;
    Vec post{side*flank*8.3,toward*17.81,0.};
    // Both riflemen take their own end doorway before moving to the
    // firing post. A single long path used to send one past his door.
    if(Class(i)==Rifle && toward*me.pos.y<13.36 && side*me.pos.x>9.33)
        post={side*12.48,toward*14.37,0.};
    if(house.owner==Team(i) && Class(i)==Gunner)post={side*11.35,toward*17.53,Height};
    if(busy && elapsed>-81 && elapsed<44 &&
        (me.pos-target.order).FlatSq()<Square(7.3))
        post={side*6.14,toward*20.68,0.};
    auto input=brain.Decide(i,match.state,match.field,&post);
    input.tap&=~uint16_t(BringBarrage);
    return input;
}
void HouseTrial::Support(Man& p,const Paving& floor) const
{
    p.support={};
    if(!p.grounded || p.Climbing() || p.height>=LowHeight || std::abs(p.pos.y)>17.58 || std::abs(p.pos.y)<6.8)return;
    const auto forward=Direction(p.yaw),right=forward.Right();
    const double prone=1.-Smooth(FlatHeight,LowHeight,p.height);
    const auto under=[&](double ahead,double side){
        const auto q=p.pos+forward*ahead+right*side;
        const auto ground=floor.Room(q,.62,.104).floor;
        const double diff=ground-p.pos.z;
        return (std::abs(diff)<.745?diff:0.)*prone;
    };
    p.support.head=Clamp(under(.27,0.),-.155,.24);
    p.support.hip=Clamp(under(-.39,0.),p.support.head-.39,p.support.head+.39);
    for(int k=0;k<2;++k)
    {
        const double d=k?1.:-1.;
        p.support.knee[k]=under(-.79,d*.24);
        p.support.ankle[k]=Clamp(under(-1.09,d*.299),p.support.hip-.47,p.support.hip+.47);
    }
}
void HouseTrial::Replan(Match& match) const
{
    for(int i=0;i<Players;++i)
    {
        auto& brain=match.crew[i];
        brain.way={};brain.node=0;brain.think=brain.decision=0.;
        auto& p=match.state.men[i];
        if(!p.Alive() || std::abs(p.pos.y)<6.2 || std::abs(p.pos.y)>17.43)continue;
        auto& floor=match.field.floor;
        if(p.Climbing()&&!floor.Room(p.climbTo,StairRise).fits(p.climbTo.z,p.height))
            p.climbLength=p.climb=0.;
        if(!p.grounded)continue;
        const auto room=floor.Room(p.pos,StairRise);
        if(!room.fits(p.pos.z,p.height))
        {
            // Fresh scree can rise around the player's boots. Bring them
            // onto its surface, never up through the ceiling to the next floor.
            Vec clear=p.pos;
            if(floor.CanStand(clear,p.height,1.95) && clear.z>=p.pos.z)p.pos=clear;
        }
        if(room.floor<p.pos.z-.28)p.grounded=false;
    }
}
Placement HouseTrial::Plant(const Match& match,int slot,Vec aim)
{
    // Called at the fixed match rate while the player holds the key.
    // Nothing is spent or scheduled until the final tick succeeds.
    const auto stop=[&](){
        const bool started=planting.ticks>0;
        Cancel();
        return started?Placement::Interrupted:Placement::Invalid;
    };
    if(slot<0||slot>=Players||busy||!match.state.Live()||
        (live && (chargeUsed || match.state.InHome(slot))))return stop();
    const auto& p=match.state.men[slot];
    if(!p.Alive()||!p.grounded||p.throwing||p.Climbing()||p.load>0.||p.aid>0.)return stop();
    Target wall;
    if(!Select(match.field,structures,Source::Charge,p.Eye(),aim,wall))return stop();
    if(!planting.ticks)planting={wall,p.pos,0,slot,p.spawn,p.hp};
    if(planting.slot!=slot || planting.life!=p.spawn || planting.health>p.hp ||
        (planting.mark.point-p.Eye()).Sq()>Square(ChargeReach) ||
        (planting.position-p.pos).Sq()>Square(.38) || (planting.mark.point-wall.point).Sq()>Square(.72) ||
        planting.mark.side!=wall.side)return stop();
    return ++planting.ticks>=Planting::Duration?Placement::Ready:Placement::Working;
}
bool HouseTrial::Arm(Target aim,int from)
{
    const bool bomb=aim.source!=Source::Charge;
    if(busy || from<0 || from>=Players || (bomb&&Class(from)!=Leader))return false;
    if(live && (bomb?sortieUsed:chargeUsed))return false;
    if(!bomb && (planting.ticks<Planting::Duration || planting.slot!=from ||
        (planting.mark.point-aim.point).Sq()>.000001 || planting.mark.side!=aim.side))return false;
    const auto& structure=structures[aim.side];
    failure=Resolve(structure,aim);
    if(!failure.changed && aim.source!=Source::Pass)return false;
    busy=true;
    author=from;
    injuries=buried=0;
    wounded=0;
    target=aim;
    Cancel();
    if(bomb)sortieUsed=true;else chargeUsed=true;
    elapsed=bomb?-Lead:-Fuse;
    bricks.clear();
    Random dice{(structure.seed*0xbebba371u+failure.end.count*0x09ee78c1u)|1u};
    for(int i=0;i<Amount;++i)
    {
        if(!(failure.changed&Bit(i)))continue;
        const double h=Level(i)==Roof?7.86:Level(i)==Room?4.98:Level(i)==Lower?1.65:3.13;
        for(int k=0;k<9;++k)
        {
            const bool outside=k<6;
            const Vec spot{Bay(i)*Width+dice.Range(-1.87,1.87),outside?-11.858:-13.53,h+dice.Range(-.48,.792)};
            const Vec velocity{dice.Range(-2.66,2.66),outside?dice.Range(.86,4.38):dice.Range(-1.76,.06),dice.Range(-2.,1.64)};
            bricks.push_back({Orient(aim.side,spot),Orient(aim.side,velocity),dice.Range(.081,.217),failure.detaches[i]+int(dice.Unit()*11.)});
        }
    }
    return true;
}
void HouseTrial::Harm(Match& match,int i,int power,Vec where,Vec push)
{
    // A friendly collapse is an environmental death. It must never award
    // points for hitting a teammate or hit that same life twice.
    const int cause=Team(author)==Team(i)?i:author;
    const int before=match.state.men[i].hp;
    match.Wound(i,cause,power,Tunic,where,push);
    if(before>match.state.men[i].hp)
    {
        const unsigned slot=1u<<i;
        if(match.state.men[i].Alive())
        {
            if(!(wounded&slot))++injuries;
            wounded|=slot;
        }
        else
        {
            if(wounded&slot)--injuries;
            wounded&=~slot;
            ++buried;
        }
    }
}
void HouseTrial::Blast(Match& match,Vec p,double reach)
{
    for(int i=0;i<Players;++i)
    {
        const auto& man=match.state.men[i];
        const Vec mid=man.pos+Up*(man.height*.53);
        const double d=(mid-p).Length();
        if(!man.Alive()||d>reach||!match.field.scene.Clear(p,mid,.107))continue;
        Harm(match,i,int(139.*(1.-Smooth(.72,reach,d))),mid,Unit(mid-p+Up*.23));
    }
}
void HouseTrial::MoveBricks(Match& match)
{
    for(auto& brick:bricks)
    {
        if(brick.spent||elapsed<brick.launch)continue;
        if(elapsed-brick.launch>=136){brick.spent=true;continue;}
        const Vec a=brick.pos;
        brick.velocity.z-=9.81*TickTime;
        const auto d=brick.velocity*TickTime;
        const auto dir=Unit(d);
        Impact wall{d.Length()+brick.size*.66};
        const bool stopped=match.field.scene.Ray(a,dir,wall);
        const Vec b=stopped?a+dir*std::max(0.,wall.range-brick.size*.66):a+d;
        for(int i=0;i<Players;++i)
        {
            const auto& man=match.state.men[i];
            if(!man.Alive() || (a-man.pos).Sq()>Square(2.56))continue;
            const auto body=Pose(man,i);
            const double r=brick.size*.73;
            const bool helmet=SegmentDistanceSq(body.head,a,b)<Square(.137+r);
            const bool bodyHit=SegmentDistanceSq(body.spine,a,b)<Square(.217+r) ||
                SegmentDistanceSq(body.pelvis,a,b)<Square(.21+r) ||
                SegmentDistanceSq(body.knee[0],a,b)<Square(.111+r) ||
                SegmentDistanceSq(body.knee[1],a,b)<Square(.111+r);
            if(!helmet&&!bodyHit)continue;
            const int damage=int(Clamp(brick.size*brick.velocity.Length()*(helmet?39.:23.),6.,122.));
            Harm(match,i,damage,b,dir);
            brick.spent=true;
            break;
        }
        brick.pos=b;
        if(stopped)brick.spent=true;
    }
}
void HouseTrial::Step(Match& match)
{
    auto& state=match.state;
    if(busy)
    {
        ++elapsed;
        if(elapsed==0)
        {
            structures[target.side].count=failure.end.count;
            const double r=target.source==Source::Dive?5.4:target.source==Source::Charge?3.57:3.23;
            Blast(match,target.point+target.normal*.24,r);
        }
        for(int i=1;i<target.Count();++i)
            if(elapsed==i*Interval)Blast(match,target.At(i)+Up*.24,3.23);
        if(elapsed>=0)
        {
            // A delayed support failure or a later bomb changes the building
            // only when the matching section actually leaves its supports.
            if(elapsed<=failure.last)structures[target.side].lost|=failure.At(elapsed);
            for(int i=0;i<Players;++i)
            {
                const auto& p=state.men[i];
                if(p.Alive()&&failure.Crushes(p.pos,elapsed))Harm(match,i,200,p.Eye(),-Up);
            }
            MoveBricks(match);
        }
        if(elapsed>=failure.last+188)busy=false;
    }
    for(auto& p:state.men) if(p.Alive())Support(p,match.field.floor);
    if(!live){state.clock=RoundTime;return;}
    house.Sample(state);
    // The final simulation tick counts. A neutral building enters sudden death.
    if(state.clock<1.e-7)
    {
        state.clock=0.;
        if(house.owner>=0)match.Results(house.owner);
        else state.phase=Overtime;
    }
}
}
