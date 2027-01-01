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
// A human may inherit a bot's seat (or vice versa). An armed charge stays
// in the world. An unfinished hold or AI intention belongs to the old pilot.
void HouseTrial::TakeSeat(int slot)
{
    if(slot<0 || slot>=Players)return;
    Cancel(slot);
    releaseCharge&=~(1u<<slot);
    if(sapper.slot==slot)sapper={};
    refuge[slot]={};
}

void HouseTrial::AdvanceRoom(Match& match,Orders inputs)
{
    const auto& state=match.state;
    if(!state.Live()){match.Advance({},this);return;}
    unsigned working=0;
    // Accept every valid radio call this tick. Rotate ties for shared surfaces.
    for(int j=0;j<Players;++j)
    {
        const int i=(j+int(state.tick%Players))%Players;
        if(!(match.humans&(1<<i)))continue;
        const unsigned bit=1u<<i;
        const auto& p=state.men[i];
        auto& input=inputs[i];
        input.tap&=~uint16_t(BringBarrage);
        if(!input.Down(FitCharge))
        {
            Cancel(i);
            releaseCharge&=~bit;
        }
        else if(!(releaseCharge&bit))
        {
            if(Carries(i) && !chargeUsed[i] && p.Alive() && !state.InHome(i))
            {
                working|=bit;
                input.held&=~uint16_t(HoldTrigger|ShortLob|AimIn|Dress|Sprint);
                input.tap&=uint16_t(ToggleLow|ToggleProne|JumpPress);
            }
            else {releaseCharge|=bit;Cancel(i);}
        }
        if(input.air==AirRequest::None || input.Down(FitCharge) || !p.Alive() || p.Climbing() ||
            p.throwing || Class(i)!=Leader)continue;
        const auto kind=input.air==AirRequest::MapArtillery?Source::Artillery:
            input.air==AirRequest::MapMortars?Source::Mortars:input.air==AirRequest::MapPass?Source::Pass:Source::Dive;
        if(IsBarrage(kind)?!BarrageReady(Team(i)):!AirReady(Team(i)))continue;
        Target request;
        const auto aim=Direction(input.yaw,input.pitch);
        const bool valid=input.air==AirRequest::QuickDive?
            Select(match.field,structures,Source::Dive,p.Eye(),aim,request):
            Plot(match.field,structures,kind,input.mark,request);
        if(valid)Arm(request,i);
    }
    match.Advance(inputs,this);
    // Finish only after simulated movement, gunfire and damage. In particular,
    // a bullet on tick 250 still interrupts this attempt without using a charge.
    for(int j=0;j<Players;++j)
    {
        const int i=(j+int(state.tick%Players))%Players;
        if(!(match.humans&(1<<i)))continue;
        const unsigned bit=1u<<i;
        if(working&bit)
        {
            const auto& man=state.men[i];
            const auto outcome=Plant(match,i,Direction(man.yaw,man.pitch));
            if(outcome!=Placement::Working)
            {
                if(outcome==Placement::Ready)Arm(planting[i].mark,i);
                releaseCharge|=bit;
                Cancel(i);
            }
        }
    }
    for(int i=0;i<Players;++i)
    {
        auto& man=match.state.men[i];
        man.fastening=planting[i].ticks;
        man.fixture=planting[i].mark.point;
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
        if(i && structures[h].lost.any() && OnBuilding(h,p.pos))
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
void HouseTrial::Support(Man& p,const Paving& floor) const
{
    p.support={};
    if(!p.grounded || p.Climbing() || p.height>=LowHeight)return;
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
        if(!p.Alive())continue;
        auto& floor=match.field.floor;
        if(p.Climbing()&&!floor.Room(p.climbTo,StairRise).fits(p.climbTo.z,p.height))
            p.climbLength=p.climb=0.;
        if(!p.grounded)continue;
        const auto room=floor.Room(p.pos,StairRise);
        if(room.floor>p.pos.z || !room.fits(p.pos.z,p.height))
        {
            // Fresh scree can rise around the player's boots. Bring them
            // onto its surface, never up through the ceiling to the next floor.
            Vec clear=p.pos;
            const double lift=room.ceiling<=p.pos.z+.01 && p.pos.z<.81?2.24-p.pos.z:1.95;
            if(floor.CanStand(clear,p.height,lift) && clear.z>=p.pos.z)
            {
                p.pos=clear;
                continue; // The old clearance describes a point below the new surface.
            }
        }
        if(room.floor<p.pos.z-.28)p.grounded=false;
    }
}
Placement HouseTrial::Plant(const Match& match,int slot,Vec aim)
{
    if(slot<0 || slot>=Players || !Carries(slot))return Placement::Invalid;
    auto& hold=planting[slot];
    // Called at the fixed match rate while the player holds the key.
    // Nothing is spent or scheduled until the final tick succeeds.
    const auto stop=[&](){
        const bool started=hold.ticks>0;
        Cancel(slot);
        return started?Placement::Interrupted:Placement::Invalid;
    };
    if(!match.state.Live()||
        (live && (chargeUsed[slot] || match.state.InHome(slot))))return stop();
    const auto& p=match.state.men[slot];
    if(!p.Alive()||!p.grounded||p.throwing||p.Climbing()||p.load>0.||p.aid>0.)return stop();
    Target wall;
    if(!Select(match.field,structures,Source::Charge,p.Eye(),aim,wall))return stop();
    if(!hold.ticks)hold={wall,p.pos,0,slot,p.spawn,p.hp};
    if(hold.slot!=slot || hold.life!=p.spawn || hold.health>p.hp ||
        (hold.mark.point-p.Eye()).Sq()>Square(ChargeReach) ||
        (hold.position-p.pos).Sq()>Square(.38) || (hold.mark.point-wall.point).Sq()>Square(.72) ||
        (hold.mark.side!=wall.side && OnBuilding(hold.mark.side,hold.mark.point)))return stop();
    return ++hold.ticks>=Planting::Duration?Placement::Ready:Placement::Working;
}
const HouseStrike* HouseTrial::FindStrike(int id) const
{
    for(int i=0;i<Active();++i)if(StrikeAt(i).number==id)return &StrikeAt(i);
    return nullptr;
}

Houses HouseTrial::Ground() const
{
    auto ground=structures;
    for(int i=0;i<Active();++i)
    {
        const auto& shot=StrikeAt(i);
        auto& lost=ground[shot.target.side].lost;
        lost&=~(shot.failure.changed&~shot.failure.Landed(shot.elapsed));
    }
    return ground;
}

// Merge the independent detachment and landing schedules. At a shared
// deadline there is one collision swap, with both houses and every hole.
// Run only on a new order / join, never in the regular 50 Hz step.
std::vector<StreetFrame> HouseTrial::Timeline() const
{
    struct Change {int tick;int index;StepChange frame;};
    std::vector<Change> changes;
    for(int i=0;i<Active();++i)
    {
        const auto& shot=StrikeAt(i);
        for(const auto& frame:shot.failure.Timeline())if(frame.tick>shot.elapsed)
            changes.push_back({time+frame.tick-shot.elapsed,i,frame});
    }
    std::stable_sort(changes.begin(),changes.end(),[](const Change& a,const Change& b){return a.tick<b.tick;});
    StreetFrame next{time,structures,Ground(),craters,tram};
    std::vector<StreetFrame> result;
    for(size_t j=0;j<changes.size();++j)
    {
        const auto& change=changes[j];
        const auto& frame=change.frame;
        const auto& hit=StrikeAt(change.index).failure;
        const auto side=hit.strike.side;
        next.tick=change.tick;
        next.walls[side].lost|=frame.walls.lost&hit.changed;
        next.ground[side].lost|=frame.ground.lost&hit.changed;
        next.tram|=frame.tram&hit.carriage.added;
        if(frame.paving)
        {
            next.paving=true;
            for(const auto& c:hit.cuts)if(c.tick==frame.tick)next.holes.push_back(c);
        }
        if(j+1==changes.size() || changes[j+1].tick!=next.tick)
        {
            result.push_back(next);
            next.paving=false;
        }
    }
    return result;
}

namespace
{
// A beam can fall only once. If a later order gets there sooner, ownership
// of its future damage transfers, without replaying any earlier impacts.
void RemovePiece(HouseStrike& shot,int id)
{
    shot.failure.changed.reset(id);
    shot.failure.detaches[id]=0;
    for(auto& b:shot.bricks)if(b.piece==id)b.spent=true;
}
}

bool HouseTrial::Arm(Target aim,int from)
{
    const bool barrage=IsBarrage(aim.source);
    const bool bomb=aim.source!=Source::Charge;
    if(Active()>=MaxActive || from<0 || from>=Players || (bomb && Class(from)!=Leader))return false;
    const int team=Team(from);
    if(barrage?!BarrageReady(team):(bomb && !AirReady(team)))return false;
    if(!bomb && (!Carries(from) || (live && chargeUsed[from])))return false;
    const auto& hold=planting[from];
    if(!bomb && (hold.ticks<Planting::Duration || hold.slot!=from ||
        (hold.mark.point-aim.point).Sq()>.000001 || hold.mark.side!=aim.side))return false;

    HouseStrike next;
    next.elapsed=barrage?-Warning(aim.source):bomb?-Lead:-Fuse;
    next.busy=true;
    next.author=from;
    next.target=aim;
    next.number=++orders;
    // Evaluate supports at the first contact, using only changes already
    // committed before that moment. Do not remove a future floor early.
    auto walls=structures[aim.side];
    auto car=tram;
    for(int i=0;i<Active();++i)
    {
        const auto& older=StrikeAt(i);
        const int contact=older.elapsed-next.elapsed;
        car|=older.failure.carriage.At(contact)&older.failure.carriage.added;
        if(older.target.side!=aim.side)continue;
        walls.lost|=older.failure.At(contact);
        if(older.elapsed<0)++walls.count;
    }
    auto& hit=next.failure;
    hit=Resolve(walls,aim,car);
    for(int i=0;i<Active();++i)
    {
        auto& other=StrikeAt(i);
        auto& old=other.failure;
        for(int j=0;j<Tram::Count;++j)if(Tram::Gone(hit.carriage.added&old.carriage.added,j))
        {
            auto& late=hit.carriage.tick[j]-next.elapsed<old.carriage.tick[j]-other.elapsed?old:hit;
            late.carriage.added&=~Tram::Bit(j);
            late.carriage.tick[j]=0;
        }
        if(other.target.side!=aim.side)continue;
        for(int j=0;j<Amount;++j)if(hit.changed[j] && old.changed[j])
            RemovePiece(hit.detaches[j]-next.elapsed<old.detaches[j]-other.elapsed?other:next,j);
    }
    next.SeedBricks();
    if(busy)concurrent.push_back(std::move(next));
    else static_cast<HouseStrike&>(*this)=std::move(next);
    Cancel(from);
    if(sapper.slot==from)sapper={};
    if(!bomb)chargeUsed[from]=true;
    else if(live && barrage)
    {
        ++barrages[team];
        if(BarrageLeft(team)>0)barrageWait[team]=SupportDelay;
    }
    else if(live)
    {
        ++flights[team];
        if(AirLeft(team)>0)airWait[team]=SupportDelay;
    }
    return true;
}
void HouseStrike::SeedBricks()
{
    const auto& aim=target;
    const auto& structure=failure.end;
    bricks.clear();
    Random dice{(structure.seed*0xbebba371u+failure.end.count*0x09ee78c1u)|1u};
    for(int i=0;i<Amount;++i)
    {
        if(!failure.changed[i])continue;
        const auto row=RowOf(i);
        const double face=Center(row),out=Outward(row);
        const double h=Level(i)==Roof?7.86:Level(i)==Room?4.98:Level(i)==Lower?1.65:3.13;
        for(int k=0;k<9;++k)
        {
            const bool outside=k<6;
            const Vec spot{Bay(i)*Width+dice.Range(-1.87,1.87),face+out*(outside?.582:-1.09),h+dice.Range(-.48,.792)};
            const Vec velocity{dice.Range(-2.66,2.66),out*(outside?dice.Range(.86,4.38):dice.Range(-1.76,.06)),dice.Range(-2.,1.64)};
            bricks.push_back({Orient(aim.side,spot),Orient(aim.side,velocity),dice.Range(.081,.217),failure.detaches[i]+int(dice.Unit()*11.),false,i});
        }
    }
}
void HouseStrike::Harm(Match& match,int i,int power,Vec where,Vec push,double force,int exposed)
{
    // A friendly collapse is an environmental death. It must never award
    // points for hitting a teammate or hit that same life twice.
    const int cause=Team(author)==Team(i)?i:author;
    const int before=match.state.men[i].hp;
    match.Wound(i,cause,power,force>0.?-1:int(Tunic),where,push,force,exposed);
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
void HouseStrike::Blast(Match& match,Vec p,double reach)
{
    const int enemy=1-Team(author);
    const auto& wire=match.state.teams[enemy].wire;
    if(wire.Exists() && (wire.pos-p).Sq()<Square(reach) && match.field.scene.Clear(p,wire.pos+Up*.38,.16))
        match.HarmRelay(enemy,author,160,wire.pos);
    for(int i=0;i<Players;++i)
    {
        const auto& man=match.state.men[i];
        const Vec mid=man.pos+Up*(man.height*.53);
        Vec origin=p;
        // A penetrating roof hit bursts in the struck compartment.
        // Check this particular drop, never a future hole in a salvo.
        if(failure.carriage.added && p.z>3.09 && (p-mid).FlatSq()<Square(1.58))
        {
            const Vec local=Tram::Local(p),rider=Tram::Local(mid);
            const int bay=Tram::Section(local.x),roof=Tram::Part(bay,Tram::Lid);
            if(Tram::Gone(failure.carriage.added,roof) && failure.carriage.tick[roof]==elapsed &&
                std::abs(rider.y)<Tram::Width && std::abs(rider.x)<Tram::Half && rider.z<3.18 &&
                Tram::Section(rider.x)==bay)
                origin=p.Flat()+Up*(mid.z+.52);
        }
        // A bomb can burst through the roof of the precise bay it
        // penetrates. Intact slabs, the next room and the floor below
        // a surviving deck still protect their occupants. Test the final
        // metres against the actual walls before the scene changes.
        if(target.source==Source::Dive && OnBuilding(target.side,target.point) &&
            (target.point-mid).FlatSq()<Square(1.83) && target.point.z>mid.z+.65)
        {
            const Vec local=Orient(target.side,target.point);
            const Vec person=Orient(target.side,mid);
            const int bay=Nearest(local.x);
            const auto row=RowAt(local.y);
            const bool upper=mid.z>Height;
            const bool ceiling=local.z>=6.32;
            const auto open=[&](Tier tier){return failure.end.Gone(bay,tier,row);};
            const bool pierced=ceiling?failure.New(bay,Roof,row) || (open(Roof) && failure.New(bay,Deck,row)):
                local.z>=3.055 && failure.New(bay,Deck,row);
            if(pierced && (upper || open(Deck)) && Nearest(person.x)==bay && RowAt(person.y)==row)
                origin=target.point.Flat()+Up*(mid.z+.53);
        }
        if(!man.Alive())
        {
            // The rendered body can have moved since the knockout.
            // Leave the precise distance and cover check to the local pose.
            if((mid-origin).Sq()<Square(reach+4.))
                match.Emit({Kind::ImpactBody,author,i,0,man.spawn,origin,{},reach});
            continue;
        }
        double d=(mid-origin).Length();
        if(d>reach || !match.field.scene.Clear(origin,mid,.107))continue;
        // A charge on the ceiling can be just over a soldier's helmet.
        // Count the nearest exposed upper body, not solely waist height.
        if(origin.z>mid.z+.36)
        {
            const auto head=Pose(man,i).head;
            if(match.field.scene.Clear(origin,head,.087))d=std::min(d,(head-origin).Length()+.16);
        }
        // Only the pressure wave carries a blast origin and exposed limbs.
        // Keep falling masonry separate, even if it hits on the same tick.
        const double pressure=1.-Smooth(.72,reach,d);
        const int damage=int(139.*pressure);
        const int limbs=damage>=man.hp?match.ExposedLimbs(origin,Pose(man,i)):0;
        Harm(match,i,damage,origin,Unit(mid-origin+Up*.23),pressure*1.12,limbs);
    }
}
void HouseStrike::MoveBricks(const Arena& field,Match* authority)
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
        const bool stopped=field.scene.Ray(a,dir,wall);
        const Vec b=stopped?a+dir*std::max(0.,wall.range-brick.size*.66):a+d;
        if(authority)for(int i=0;i<Players;++i)
        {
            const auto& man=authority->state.men[i];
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
            Harm(*authority,i,damage,b,dir);
            brick.spent=true;
            break;
        }
        brick.pos=b;
        if(stopped)brick.spent=true;
    }
}
void HouseStrike::AdvanceStrike(Match& match,HouseTrial& street)
{
    auto& state=match.state;
    if(street.live)Withdraw(match);
    ++elapsed;
    for(const auto& cut:failure.cuts)if(cut.tick==elapsed)street.craters.push_back(cut);
    if(elapsed==0)
    {
        ++street.structures[target.side].count;
        if(street.live && OnBuilding(street.house.goal,target.point))
        {
            const auto p=Orient(street.house.goal,target.point);
            const auto row=RowAt(p.y);
            const int n=Nearest(p.x);
            if(row!=Hall && failure.New(n,Lower,row))
            {
                street.breach=Orient(street.house.goal,{Width*n,Center(row)-1.96*Outward(row),0.});
                street.breachedBy=Team(author);
                street.breachUntil=state.tick+18*TickRate;
            }
        }
        if(!IsBarrage(target.source))
        {
            const double r=target.source==Source::Dive?5.4:target.source==Source::Charge?3.57:3.23;
            Blast(match,target.point+target.normal*.24,r);
        }
    }
    if(IsBarrage(target.source))
    {
        if(elapsed>=0 && elapsed<=target.LastImpact() && elapsed%target.Gap()==0)
        {
            const auto at=target.At(elapsed/target.Gap())+Up*.19;
            const bool heavy=target.source==Source::Artillery;
            const double shock=heavy?11.5:9.;
            Blast(match,at,heavy?4.7:3.5);
            for(int i=0;i<Players;++i)
            {
                auto& man=state.men[i];
                if(!man.Alive() || man.Safe() || state.InHome(i))continue;
                const double distance=(man.Eye()-at).Length();
                if(distance>shock || !match.field.scene.Clear(at,man.Eye(),.08))continue;
                man.suppressed=Clamp(man.suppressed+(heavy?.95:.71)*(1.-Smooth(1.5,shock,distance)));
            }
        }
    }
    else for(int i=1;i<target.Count();++i)
        if(elapsed==i*Interval)Blast(match,target.At(i)+Up*.24,3.23);
    if(elapsed>=0)
    {
        // A delayed support failure or a later bomb changes the building
        // only when the matching section actually leaves its supports.
        if(elapsed<=failure.last)
        {
            street.structures[target.side].lost|=failure.At(elapsed);
            street.tram|=failure.carriage.At(elapsed)&failure.carriage.added;
        }
        for(int i=0;i<Players;++i)
        {
            const auto& p=state.men[i];
            if(p.Alive()&&failure.Crushes(p.pos,elapsed))Harm(match,i,200,p.Eye(),-Up);
        }
        MoveBricks(match);
    }
    if(elapsed>=failure.FinishTick())busy=false;
}

void HouseTrial::Step(Match& match)
{
    auto& state=match.state;
    // One tick of active play advances both clocks, even during a strike.
    if(live)for(int team:{0,1})
    {
        if(airWait[team]>0)--airWait[team];
        if(barrageWait[team]>0)--barrageWait[team];
    }
    time=int(state.tick);
    if(busy)
    {
        AdvanceStrike(match,*this);
        for(auto& shot:concurrent)shot.AdvanceStrike(match,*this);
        std::erase_if(concurrent,[](const HouseStrike& shot){return !shot.busy;});
        if(!busy && !concurrent.empty())
        {
            static_cast<HouseStrike&>(*this)=std::move(concurrent.front());
            concurrent.erase(concurrent.begin());
        }
    }
    for(auto& p:state.men) if(p.Alive())Support(p,match.field.floor);
    if(!live){state.clock=RoundTime;return;}
    house.Sample(state);
    if(!craters.empty())IncomingFire(match);
    if(state.clock>0.)Assault(match);
    for(int j=0;j<Players;++j)
    {
        auto& man=state.men[j];
        man.fastening=planting[j].ticks;
        man.fixture=planting[j].mark.point;
    }
    // The final simulation tick counts. A neutral building enters sudden death.
    if(state.clock<1.e-7)
    {
        state.clock=0.;
        if(house.owner>=0)match.Results(house.owner);
        else state.phase=Overtime;
    }
}
}
