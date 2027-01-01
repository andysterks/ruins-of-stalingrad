#include "HouseRoom.h"
#include "Play/HouseWire.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

void Require(bool pass,const char* invariant)
{
    if(!pass)throw std::runtime_error(invariant);
}

// Walk at the door from the street, lie down on the crest, then enter the
// building. Repeat in reverse with exactly the same controls and no jump.
void CrossEnds(const Arena& block)
{
    for(double side:{-1.,1.})for(double end:{-1.,1.})for(double inward:{-1.,1.})
    {
        Man player;
        Equip(player,0);
        const Vec toward{-end*inward,0.,0.};
        const Vec crest{end*20.56,side*17.34,0.};
        const Vec start=crest-toward*3.08,finish=crest+toward*3.08;
        player.pos=start;
        player.yaw=toward.Heading();
        Require(block.floor.Path(start,finish),"navigation route over the end bank");
        Input walk;
        walk.yaw=player.yaw;
        int pause=0;
        bool rested=false,crouched=false;
        for(int step=0;step<302;++step)
        {
            if(!pause && (player.pos-crest).Dot(toward)>-.32)pause=1;
            walk.forward=pause && pause<81?0.:1.;
            walk.tap=pause==13 || pause==58?ToggleProne:0;
            walk.held=pause>=59 && pause<78?HoldDuck:0;
            Prepare(player,0,walk);
            Locomotion(player,0,block,walk,false);
            Require(!player.Climbing(),"forced mantle on rubble");
            if(player.grounded && player.pos.z>.40)
            {
                rested|=player.Down() && player.height<.53;
                crouched|=player.Low();
            }
            if(pause)++pause;
            if((player.pos-finish).Dot(toward)>0.)break;
        }
        if(!rested || !crouched || (player.pos-finish).Dot(toward)<=0.)
            std::cerr<<"end "<<end<<" side "<<side<<" inward "<<inward<<" prone "<<rested<<" crouch "<<crouched
                <<" at "<<player.pos.x<<","<<player.pos.y<<","<<player.pos.z<<"\n";
        Require(rested && crouched,"prone and crouch at the crest");
        Require((player.pos-finish).Dot(toward)>0.,"walk across the end bank");
    }
}
void Distribution(const Arena& block)
{
    const auto& area=block.Info();
    double total=0.;
    int quadrant[4]{};
    constexpr int trials=1536;
    for(uint32_t i=0;i<trials;++i)
    {
        const auto homes=Structures(10386887u*i+889907u);
        const Vec center{0.,-.78,0.};
        Target order,copy;
        Require(Plot(block,homes,Source::Mortars,center,order) && Plot(block,homes,Source::Mortars,center,copy),"valid order");
        Require(order.Count()==6 && order.LastImpact()==375,"cadence");
        for(int j=0;j<Shells;++j)
        {
            const auto p=order.At(j);
            const Vec d=p-center;
            Require((copy.At(j)-p).Sq()==0. && d.FlatSq()<=Square(MortarRadius),"reproducible circular radius");
            total+=d.FlatSq()/Square(MortarRadius);
            ++quadrant[int(d.x>0.)*2+int(d.y>0.)];
        }
        const auto impact=Resolve(homes[order.side],order);
        Require(impact.changed.none() && impact.cuts.size()<=Shells,"intact buildings still shelter players");
        for(const auto& cut:impact.cuts)
            Require(cut.radius<=ShellPits.back() && cut.tick%MortarInterval==0 &&
                (cut.spot-order.At(cut.tick/MortarInterval)).FlatSq()==0.,"precise shell cut");
        const Vec edge=i%3==0?area.Home(i%2):Vec{i%2?area.west:area.east,i%5?area.depth:-area.depth,0.};
        Require(Plot(block,homes,Source::Mortars,edge,order),"edge marks remain legal");
        for(int j=0;j<Shells;++j)
        {
            const auto p=order.At(j);
            Require(p.x>=area.west && p.x<=area.east && std::abs(p.y)<=area.depth &&
                (p-edge).FlatSq()<=Square(MortarRadius) && (p-area.Home(0)).FlatSq()>=Square(8.9) &&
                (p-area.Home(1)).FlatSq()>=Square(8.9),"reroll unsafe samples near boundaries and spawns");
        }
    }
    total/=trials*Shells;
    for(int count:quadrant)Require(std::abs(count-trials*Shells/4)<trials*Shells*.025,"all sectors receive rounds");
    Require(std::abs(total-.5)<.02,"uniform area, no centre bias");
    std::cout<<"Scatter: "<<trials*Shells<<" open and "<<trials*Shells<<" edge rounds, mean squared radius "<<total<<"\n";
}
void Artillery(Field::StreetWorks& build)
{
    const auto& arena=build.Original();
    const auto& bounds=arena.Info();
    int contacts[2]{},quadrants[4]{},total=0;
    for(uint32_t i=1;i<=1536;++i)
    {
        const auto homes=Structures(43289u*i+38147u);
        const Vec edge=i%3==0?bounds.Home(i%2):Vec{i%2?bounds.west:bounds.east,i%5?bounds.depth:-bounds.depth,0.};
        for(auto at:{Vec{},edge})
        {
            Target chosen,repeat;
            Require(Plot(arena,homes,Source::Artillery,at,chosen) &&
                Plot(arena,homes,Source::Artillery,at,repeat),"map-wide artillery request");
            Require(chosen.Count()==8 && chosen.Gap()==TickRate && chosen.LastImpact()==7*TickRate,"battery cadence");
            const auto damage=Resolve(homes[chosen.side],chosen);
            for(int j=0;j<chosen.Count();++j)
            {
                const Vec p=chosen.At(j);
                Require((p-repeat.At(j)).Sq()==0. && (p-at).FlatSq()<=Square(ArtilleryRadius),"consistent heavy shell scatter");
                Require(p.x>=bounds.west && p.x<=bounds.east && std::abs(p.y)<=bounds.depth &&
                    (p-bounds.Home(0)).FlatSq()>=Square(8.9) && (p-bounds.Home(1)).FlatSq()>=Square(8.9),
                    "battery respects protected starts");
                for(int k=0;k<j;++k)Require((p-chosen.At(k)).FlatSq()<=Square(BatterySpread),"battery grouping");
                if(at.Sq()==0.)++quadrants[int(p.x>=0.)*2+int(p.y>=0.)];
                const auto house=SideOf(p);
                if(OnBuilding(house,p))
                {
                    Require(house==chosen.side,"damage routed to actual house");
                    const auto local=Orient(house,p);
                    const auto id=Id(Nearest(local.x),Roof,RowAt(local.y));
                    Require(damage.changed[id] && damage.detaches[id]<=j*HeavyInterval,"shell opens roof on contact");
                    ++contacts[house];
                }
                ++total;
            }
            for(const auto& cut:damage.cuts)Require(cut.radius>=HeavyPits.front() && cut.radius<=HeavyPits.back() &&
                cut.tick%HeavyInterval==0 && (cut.spot-chosen.At(cut.tick/HeavyInterval)).FlatSq()==0.,"correct high explosive pit");
        }
    }
    for(int count:quadrants)Require(std::abs(count-total/8)<total*.022,"no directional bias");
    Require(contacts[0]>100 && contacts[1]>100,"street orders may strike either house");
    Field::HouseRoom room(build);
    Match match(room.district);
    auto& run=room.run;
    run.Begin(match,859,true);
    match.Attendance(63);
    for(int t=0;t<60*TickRate;++t)match.Advance({},&run);
    Target volley{Source::Artillery,{-13.,-2.,0.},Up,{-4.,-2.,0.},West17};
    volley.tail={Vec{-7.,-2.,0.},{-1.,-2.,0.},{5.,-2.,0.},
        {-15.,-8.,0.},{-6.,-7.,0.},{0.,-7.,0.},{5.,-8.,0.}};
    auto& exposed=match.state.men[1];
    exposed.pos=volley.point;exposed.protection=0.;
    Require(run.Arm(volley,0) && !run.BarrageReady(0) && run.BarrageLeft(0)==2 && run.BarrageSeconds(0)==60 && run.AirLeft(0)==5 && run.AirReady(0),"artillery uses barrage only");
    for(int t=1;t<HouseTrial::ArtilleryWarning;++t)run.Step(match);
    Require(exposed.hp==100 && run.craters.empty(),"warning before battery fires");
    run.Step(match);
    Require(exposed.hp==0 && run.craters.size()==1,"heavy first impact");
    for(int n=1;n<HeavyShells;++n)
    {
        for(int j=1;j<HeavyInterval;++j)run.Step(match);
        Require(run.craters.size()==size_t(n),"no artillery impact early");
        run.Step(match);
        Require(run.craters.size()==size_t(n+1) && (run.craters.back().spot-volley.At(n)).FlatSq()==0.,
            "one artillery impact per second at the called position");
    }
    while(run.busy)run.Step(match);
    Require(!run.Arm({Source::Mortars},0) && run.craters.size()==8,"cannot double-spend barrage");
    auto ticket=std::make_shared<bool>(true);
    const auto stage=build.Prepare(0,run.structures,run.structures,run.craters,ticket).result.get();
    auto& floor=room.district.floor;
    floor.Apply(arena.floor,stage->floor);
    for(const auto& c:run.craters)
    {
        const auto depth=-floor.Room(c.spot,.2,.04).floor;
        Require(depth>.55 && depth<.84,"heavy ground crater depth");
        // Compare the same path before and after impact. The existing
        // street barricade cuts one of the axes of the third hole.
        int crossings=0;
        for(int k=0;k<8;++k)
        {
            const Vec dir=Direction(k*Pi/4.)*2.7;
            Vec a=c.spot-dir,b=c.spot+dir;
            if(!arena.floor.Path(a,b))continue;
            // Larger rims can lift the endpoint 24 cm above the old
            // street. Walk to the actual bank, including any rise there.
            Require(floor.CanStand(a,FullHeight,StairRise) && floor.CanStand(b,FullHeight,StairRise),
                "both artillery banks remain walkable");
            Require(floor.Path(a,b),"a previously open crossing was blocked by an artillery crater");
            ++crossings;
        }
        Require(crossings>=2,"walk both ways across every artillery crater");
    }
    std::cout<<"Artillery: "<<total<<" rounds, both houses, 8 walkable heavy pits, timing and support budget passed\n";
}
void Stages(Field::StreetWorks& build)
{
    Field::HouseRoom room(build);
    Match match(room.district);
    auto& trial=room.run;
    trial.Begin(match,859,true);
    match.Attendance(63);
    for(int t=0;t<60*TickRate;++t)match.Advance({},&trial);
    Target volley{Source::Mortars,{-10.,-.75,0.},Up,{0.,-4.,0.},West17};
    volley.tail={Vec{-6.4,-.75,0.},{-2.8,-.75,0.},{.8,-.75,0.},{4.4,-.75,0.},{8.,-.75,0.}};
    const auto resolve=Resolve(trial.structures[West17],volley);
    Require(resolve.cuts.size()==6 && resolve.Timeline().size()==6,"six terrain changes");
    auto weak=trial.structures[West17];
    weak.lost.set(Id(0,Lower,Street));
    auto wall=volley;
    wall.tail[4]={0.,-14.,10.32};
    const auto failure=Resolve(weak,wall);
    Require(failure.New(0,Deck,Street) && failure.At(374).none() && failure.At(381).any() && failure.changed.count()<=4,
        "only a weakened section collapses on an actual hit");
    // Replace just the last street impact with a roof hit. One soldier
    // stands directly under that roof and one on the first impact.
    auto& sheltered=match.state.men[1];
    auto& exposed=match.state.men[3];
    sheltered.pos={0.,-14.,Height};sheltered.protection=0.;
    exposed.pos=volley.point;exposed.protection=0.;
    Require(trial.Arm(wall,0),"initial mortar call");
    for(int i=1;i<HouseTrial::MortarWarning;++i)trial.Step(match);
    Require(exposed.hp==100 && trial.craters.empty(),"warning precedes first impact");
    trial.Step(match);
    Require(exposed.hp==0 && trial.craters.size()==1,"shell lands and hits exposed player on tick 200");
    while(trial.busy)trial.Step(match);
    Require(sheltered.hp==100 && trial.craters.size()==5,"intact overhead cover");
    // Build a street section exactly as the hosting queue does.
    auto ticket=std::make_shared<bool>(true);
    const auto stage=build.Prepare(0,trial.structures,trial.structures,resolve.cuts,ticket).result.get();
    room.district.floor.Apply(build.Original().floor,stage->floor);
    for(const auto& cut:resolve.cuts)
    {
        const auto& pavement=room.district.floor;
        const double depth=-pavement.Room(cut.spot,.2,.04).floor;
        Require(depth>.14 && depth<.36,"shallow playable craters");
        Require(pavement.Path(cut.spot-East*1.62,cut.spot+East*1.62),"walk out of a shell crater");
    }
    CrossEnds(room.district);
}
}
int Mortars()
{
    try
    {
        auto block=std::make_unique<Volga::Field::StreetWorks>();
        CrossEnds(block->Original());
        Distribution(block->Original());
        Stages(*block);
        Artillery(*block);
        std::cout<<"Mortars: shelter, timing, weakened wall, shell pits and 16 crossings without vaulting passed\n";
        return 0;
    }
    catch(const std::exception& error)
    {
        std::cerr<<"FAIL mortar test: "<<error.what()<<"\n";
        return 1;
    }
}
