#include "Art/Fracture.h"
#include "Play/HouseWire.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

void Check(bool pass,const char* test)
{
    if(!pass)throw std::runtime_error(test);
}

struct Site
{
    Works base;
    Structure shell;

    Site()
    {
        base.collapseSite=true;
        base.Build(Tenements);
        shell.Split(base);
    }
    Arena Make(const Houses& state,bool navigation=false) const
    {
        Works cut=base;
        shell.Assemble(cut,state,state);
        Arena scene;
        scene.Build(cut,navigation);
        return scene;
    }
};

void ExposedEdges(const Site& site)
{
    for(auto h:Both)for(auto row:{Street,Rear})
    {
        Houses homes=Structures(735);
        State& walls=homes[h];
        const auto local=[&](Vec p){return Orient(h,p);};
        for(int n=-1;n<=1;++n)
            for(auto tier:{Room,Roof,Deck,Lower})walls.lost.set(Id(n,tier,row));
        auto partial=site.Make(homes);
        const double y=row==Street?Spine:BackSpine;
        const Vec stand=local({-.48,y+Outward(row)*.021,0.});
        Match match(partial);
        HouseTrial trial;
        trial.Begin(match,735,false);
        trial.structures=homes;
        auto& s=match.state.men[0];
        s.pos=stand;
        s.grounded=partial.floor.CanStand(s.pos,FullHeight,2.24);
        Check(s.grounded,"stand on rubble beneath exposed beam");
        for(int i=1;i<=Planting::Duration;++i)
            Check(trial.Plant(match,0,Up)==(i==Planting::Duration?Placement::Ready:Placement::Working),
                "place a second charge on the underside of an exposed beam");
        const auto mark=trial.planting[0].mark;
        Check(mark.support==Id(0,Deck,Hall),"beam traces to the surviving corridor rather than the hole");
        Check(trial.Arm(mark) && trial.failure.New(0,Deck,Hall),"blow out actual support");
        Check(!trial.failure.New(1,Deck,Hall),"do not strip adjacent support");
        walls=trial.failure.end;
        const auto after=site.Make(homes);
        Impact above{9.2};
        Check(!after.scene.Ray(s.Eye(),Up,above),"no replacement beam at the same point");
        auto footing=stand;
        Check(after.floor.CanStand(footing,FullHeight,2.24) && after.floor.Room(footing,.28,.1).ceiling>6.,
            "no phantom walking surface");
        Target span;
        Check(Select(partial,homes,Source::Charge,local({Width*1.49,Center(row)-Outward(row)*2.,1.62}),Up,span)
            && span.support==Id(2,Deck,row) && Resolve(homes[h],span).New(2,Deck,row),
            "joist along a side cut loads its intact neighbour");
    }
}

void CheckPile(const Arena& field,House h,const Fabric& pile)
{
    const auto here=[&](Vec p){return Orient(h,p);};
    const auto& floor=field.floor;
    // The destroyed building should no longer have a level corridor
    // between rows of wall rubble. Compare multiple transverse strips.
    int thin=0;
    double highest=0.,volume=0.;
    for(int i=-35;i<=35;++i)
    {
        double inHall=0.;
        for(int j=-10;j<=10;++j)
        {
            const auto p=here({i*.5,Center(Hall)+j*.5,0.});
            const double z=floor.Room(p,2.36,.04).floor;
            Check(z>=-.06 && z<2.25,"rubble has a walkable top surface");
            highest=std::max(highest,z);
            volume+=.25*z;
            if(std::abs(j)<=2)inHall=std::max(inHall,z);
        }
        if(inHall<.45)++thin;
    }
    std::cout<<"House "<<Number(h)<<" occupied volume "<<int(volume)<<" m3, highest "
        <<highest<<" m, low sections "<<thin<<"/71, triangles "<<pile.main.indices.size()/3<<"\n";
    Check(thin<19 && volume>285. && highest>1.48,"a deep, continuous pile crosses the old hall");
    Check(pile.main.indices.size()/3<143000,"bound rubble geometry");
    // Walk into the pile at an angle and back out. Use the two new
    // contact heights. No climb command, teleport or removed collision.
    for(int k=-6;k<=6;++k)
    {
        // Start on the house side of the freestanding garden walls.
        auto a=here({k*2.5-1.35,-10.63,0.});
        auto b=here({k*2.5+1.35,-24.,0.});
        Check(floor.CanStand(a,FullHeight,2.24) && floor.CanStand(b,FullHeight,2.24),
            "standing approaches on both sides");
        Check(floor.Path(a,b) && floor.Path(b,a),"cross the whole ruin diagonally in both directions");
    }
}

void Level(const Site& site)
{
    // Strike the two exterior rows only. The passage and stairs should
    // lose their bearings without a third strike on invisible supports.
    for(auto h:Both)
    {
        auto homes=Structures(189);
        const auto local=[&](Vec p){return Orient(h,p);};
        auto& state=homes[h];
        const auto standing=site.Make(homes);
        Target stair;
        Check(Select(standing,homes,Source::Charge,local({16.62,-28.,2.04}),-Up,stair)
            && stair.support==Id(4,Deck,Rear) && Resolve(state,stair).New(4,Deck,Rear),
            "exterior staircase shares the landing");
        for(auto row:{Street,Rear})for(int n=-4;n<=4;++n)
        {
            const Vec at=local({Width*n,Center(row)-Outward(row),6.62});
            const Target bomb{Source::Dive,at,Up,at,h};
            for(int i=0;i<2;++i)state=Resolve(state,bomb).end;
        }
        for(auto row:Rows)for(int n=-4;n<=4;++n)for(auto tier:{Lower,Deck,Room,Roof})
            Check(state.Gone(n,tier,row),"no remaining floor or wall over a destroyed house");
        const auto piles=Debris(h,state);
        Check(piles.main.anchors.empty(),"no unsupported timbers");
        for(const auto& v:piles.main.vertices)Check(v.z<2.4,"all remaining rubble on the ground");
        auto flattened=site.Make(homes,true);
        CheckPile(flattened,h,piles);
        for(double y:{-13.42,Center(Hall),-21.63,-26.})
            for(int n=-4;n<=4;++n)
            {
                Impact check{11.8};
                Check(!flattened.scene.Ray(local({n*Width+.22,y,2.55}),Up,check),"empty skyline in collision");
            }
        for(double s:{1.,-1.})
        {
            auto at=local({-23.5*s,-17.94,0.});
            const auto to=local({23.5*s,-17.94,0.});
            if(!flattened.floor.Path(at,to))
            {
                for(int j=1;j<=304;++j)
                {
                    at.x=to.x*(j/152.-1.);
                    if(!flattened.floor.CanStand(at))
                    {
                        std::cerr<<"Ground passage stopped at "<<at.x<<", "<<at.y<<" from height "<<at.z
                            <<" toward "<<flattened.floor.Room(at,.95).floor<<"\n";
                        break;
                    }
                }
                Check(false,"ground passage remains traversable");
            }
        }
        const auto route=flattened.walk.Route(flattened.floor,local({25.,-1.,0.}),local({0.,-17.75,0.}));
        Check(route.found,"bots can still reach the ruins");
        Match match(flattened);
        HouseTrial test;
        test.Begin(match,6,true);
        test.house.goal=h;
        auto& s=match.state.men[2];
        s.pos=local({0.,-17.9,0.});
        s.grounded=true;
        test.Replan(match);
        const double crest=flattened.floor.Room(local({0.,-17.9,0.}),2.24).floor;
        Check(s.pos.z>=crest-.01 && s.grounded,"reground player when passage fills");
        for(int k=0;k<Occupation::Hold;++k)test.house.Sample(match.state);
        Check(test.house.owner==Team(2),"capture the fully levelled footprint");
    }
}

void Blasts(const Arena& scene)
{
    for(auto kind:{Source::Charge,Source::Dive,Source::Mortars})for(bool low:{false,true})
    {
        HouseTrial trial;
        Match match(scene);
        trial.Begin(match,349,true);
        trial.airWait[0]=trial.barrageWait[0]=0; // post-warmup blast fixture
        match.Attendance(63);
        auto& target=match.state.men[1];
        const Vec at{-1.7,-.68,0.};
        target.pos=at+North*.26;
        target.protection=0.;
        if(low){target.height=FlatHeight;target.stance=Prone;}
        auto& distant=match.state.men[3];
        distant.pos=at+North*2.64;
        distant.protection=0.;
        auto& safe=match.state.men[5];
        safe.pos=at-North*.45;
        safe.protection=1.;
        Target hit{kind,at,Up,at,West17};
        if(kind==Source::Charge)
        {
            auto& user=match.state.men[0];
            user.pos=at;user.grounded=true;user.protection=0.;
            for(int i=1;i<=Planting::Duration;++i)trial.Plant(match,0,-Up);
            hit=trial.planting[0].mark;
            user.pos=at-East*5.8;
        }
        if(kind==Source::Mortars)for(int k=1;k<Shells;++k)hit.tail[k-1]=at+East*(3.+k);
        Check(trial.Arm(hit,0),"arm blast");
        trial.elapsed=-1;
        trial.Step(match);
        Check(target.hp==0 && match.state.stats[1].deaths==1 && match.state.stats[0].kills==1,
            "direct blast fatal once");
        Check(distant.hp>0 && distant.hp<100 && safe.hp==100,"wounds at fringe and protected spawn");
        Wire::Writer bytes;
        Wire::Encode(bytes,match.state,{},match.events,&trial);
        Wire::Message sample;
        Check(Wire::Decode(bytes.data,sample),"decode explosion");
        int hits=0;
        for(const auto& e:sample.effects)if(e.to==1 && e.what==Kind::Knockout)
        {
            Check(e.detail==-1 && e.strength>=.73 && e.extra>0 && (e.spot-at).Length()<.45,
                "clients receive a close explosive reaction with impulse, origin and exposed joints");
            ++hits;
        }
        Check(hits==1,"single knockout");
    }
    for(auto h:Both)for(bool through:{false,true})
    {
        const auto local=[&](Vec p){return Orient(h,p);};
        HouseTrial trial;
        Match match(scene);
        trial.Begin(match,194,true);
        trial.airWait[0]=trial.barrageWait[0]=0; // post-warmup blast fixture
        match.Attendance(63);
        auto& victim=match.state.men[1];
        auto& beside=match.state.men[3];
        victim.pos=local({.4,-14.66,Height});
        beside.pos=local({Width,-14.66,Height});
        victim.protection=beside.protection=0.;
        const auto spot=local({.4,-14.66,6.62});
        Target hit{through?Source::Dive:Source::Mortars,spot,Up,spot,h};
        Check(trial.Arm(hit),"order over room");
        trial.elapsed=-1;
        trial.Step(match);
        Check((victim.hp==0)==through && beside.hp==100,"only the penetrated room receives direct force");
        if(through)
        {
            const auto blast=std::find_if(match.events.begin(),match.events.end(),[](const auto& e){
                return e.what==Kind::Knockout && e.to==1 && e.detail==-1 && e.extra && e.strength>.73;
            });
            Check(blast!=match.events.end(),"direct Stuka strike does not become a normal fall");
        }
    }
}
}

int Ruins()
{
    try
    {
        const Site site;
        ExposedEdges(site);
        Level(site);
        Blasts(site.Make({}));
        std::cout<<"Ruins: exposed beam, joist, stair, entire house, capture, close blasts and protected rooms passed\n";
        return 0;
    }
    catch(const std::exception& e){std::cerr<<"FAIL ruins: "<<e.what()<<"\n";return 1;}
}
