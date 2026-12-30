#include "Art/Fracture.h"
#include "Play/HouseTrial.h"
#include <bit>
#include <set>
#include <iostream>
#include <chrono>

using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;
namespace
{
int faults=0;
void Check(bool ok,const char* name)
{
    if(!ok){std::cerr<<"FAIL "<<name<<'\n';++faults;}
}
void Report(const Failure& f)
{
    std::cout<<"run "<<f.end.seed<<"  ";
    for(Tier t:{Roof,Room,Deck,Lower,Balcony})
    {
        for(int n=-4;n<=4;++n)std::cout<<(f.New(n,t)?'#':'.');
        std::cout<<' ';
    }
    std::cout<<"  last tick "<<f.last<<"\n";
}
}
int Collapse()
{
    const auto begin=std::chrono::steady_clock::now();
    Works street;
    street.collapseSite=true;
    street.Build(Tenements);
    Arena intact;
    intact.Build(street);
    Structure shell;
    shell.Split(street);
    auto after=[&](State state,bool routes=true){
        Works cut=street;
        shell.Assemble(cut,state,Debris(state));
        Arena map;
        map.Build(cut,routes);
        return map;
    };
    auto pristine=after({});
    int changed=0;
    for(int i=0;i<180;++i)for(int j=0;j<53;++j)
    {
        const Vec eye{-17.821+.199*i,-6.,.117+.19*j};
        Impact a,b;
        if(intact.scene.Ray(eye,-East,a)!=pristine.scene.Ray(eye,-East,b)||
            std::abs(a.range-b.range)>.003)++changed;
    }
    std::cout<<"Original vs segmented street, changed rays "<<changed<<" of 9540\n";
    Check(!changed,"intact views preserved");
    Target bomb,bag,other;
    const Vec lookout{5.49,-2.,1.62};
    const Vec placement{5.49,-10.64,1.62};
    Check(Select(pristine,{1},Source::Dive,lookout,-East,bomb),"select street window");
    Check(Select(pristine,{1},Source::Charge,placement,-East,bag),"place breach charge");
    Check(!Select(pristine,{1},Source::Charge,lookout,-East,other),"satchel needs reach");
    Check(!Select(pristine,{1},Source::Dive,lookout,East,other),"other house remains intact");
    std::cout<<"Target "<<bomb.point.x<<","<<bomb.point.y<<","<<bomb.point.z<<" / charge "<<bag.point.x<<","<<bag.point.y<<","<<bag.point.z<<"\n";
    std::set<Mask> seen;
    int late=0,porch=0,undercut=0;
    for(unsigned i=1;i<=512;++i)
    {
        const auto f=Resolve({i},bomb);
        const auto g=Resolve({i},bomb);
        Check(f.changed==g.changed && f.detaches==g.detaches && f.changed,"deterministic outcome");
        Check(f.At(-1)==0 && f.At(f.last)==f.changed,"failure order");
        Mask previous=0,landed=0;
        int tick=-1;
        const auto stages=f.Timeline();
        for(const auto& stage:stages)
        {
            Check(stage.tick>tick && f.At(stage.tick)==stage.walls.lost,"collision changes follow the fall");
            Check((previous&stage.walls.lost)==previous && !(stage.ground.lost&~stage.walls.lost),"no premature rubble");
            Check((landed&stage.ground.lost)==landed,"ground cannot heal");
            previous=stage.walls.lost;
            landed=stage.ground.lost;
            tick=stage.tick;
        }
        Check(previous==f.changed && landed==f.changed && stages.size()<=14,"bounded complete collapse");
        if(seen.insert(f.changed).second && seen.size()<=16)Report(f);
        if(f.last>23)++late;
        if(f.New(1,Balcony))++porch;
        if(f.New(1,Lower))++undercut;
        for(int n=-4;n<=4;++n)
        {
            Check(!f.New(n,Deck)||f.New(n,Room),"no floating wall");
            Check(!f.New(n,Room)||f.New(n,Roof),"no floating roof");
        }
        const auto b=Resolve({i},bag);
        Check(b.New(1,Lower) && std::popcount(b.changed)<=5,"contained satchel");
        Check(!f.Crushes({5.4,-17.2,0.},24),"protected corridor");
        Check(!f.Crushes({5.4,13.,0.},24),"no cross-map damage");
        Check(f.Crushes({5.4,-14.,3.32},24),"occupant exposed under falling roof");
    }
    std::cout<<"512 hits: "<<seen.size()<<" unique shapes, "<<late<<" delayed, "<<porch<<" porches, "<<undercut<<" removed lower wall\n";
    Check(seen.size()>=8 && late>0 && undercut>0 && undercut<512,"different structures");
    int onTarget=0,miss=0;
    for(unsigned i=1;i<=10000;++i)
    {
        const auto pair=Pattern({i},{});
        const bool near0=pair[0].Length()<=MarkRadius,near1=pair[1].Length()<=MarkRadius;
        if(near0||near1)++onTarget;
        else ++miss;
        const auto repeat=Pattern({i},{});
        Check((repeat[0]-pair[0]).Sq()==0.&&(repeat[1]-pair[1]).Sq()==0.,"repeatable scatter");
    }
    std::cout<<"Light bomber 10000 passes: "<<onTarget<<" in circle / "<<miss<<" clean misses\n";
    Check(onTarget>=5000&&onTarget<=7500,"area accuracy");
    int clean=0;
    for(unsigned seed=1;seed<=512;++seed)
    {
        Target light;
        const State start{seed};
        Check(Select(pristine,start,Source::Pair,lookout,-East,light),"light bomber mark");
        const auto strike=Resolve(start,light);
        const auto offBuilding=!OnFront(light.point)&&!OnFront(light.second);
        if(offBuilding)++clean;
        Check(!offBuilding||(!strike.changed&&strike.Timeline().empty()),"clear misses leave walls untouched");
        int roofs=0;
        for(int n=-4;n<=4;++n)
        {
            Check(!strike.New(n,Lower)&&!strike.New(n,Deck),"light pass preserves downstairs");
            roofs+=strike.New(n,Roof);
            for(auto layer:{Roof,Room,Balcony})
                if(strike.New(n,layer))
                    Check((OnFront(light.point)&&n==Nearest(light.point.x)) ||
                        (OnFront(light.second)&&n==Nearest(light.second.x)),"no damage beyond hit bays");
        }
        Check(roofs<=2,"two small bombs at most");
    }
    Check(clean>0 && clean<512,"both hit and miss the house");
    std::cout<<clean<<" of 512 light passes missed the entire street facade\n";
    auto checkRoutes=[&](State state)
    {
        auto map=after(state);
        for(int sign:{-1,1})
        {
            const auto path=map.walk.Route(map.floor,{sign*24.,-1.,0.},{0.,-17.61,0.});
            Check(path.found,"enter from either end of line");
            const auto top=map.walk.Route(map.floor,{0.,-17.61,0.},{sign*12.,-17.61,3.32});
            Check(top.found,"both upstairs corridors remain connected");
        }
        Check(map.floor.Path({-16.,-17.94,0.},{16.,-17.94,0.}),"ground spine open");
    };
    const Vec a{5.49,-9.71,1.543},b{5.49,-13.74,1.543};
    Check(!pristine.scene.Clear(a,b),"intact masonry stops round");
    Check(!pristine.floor.Path({4.98,-10.,0.},{4.98,-14.,0.}),"intact wall blocks entry");
    const auto opened=Resolve({191u},bag);
    Report(opened);
    auto breach=after(opened.end);
    Check(breach.scene.Clear(a,b),"charge opens sightline");
    Check(breach.floor.Path({4.98,-10.,0.},{4.98,-14.,0.}),"enter through hole");
    Check(breach.floor.Path({4.98,-14.,0.},{4.98,-10.,0.}),"leave through hole");
    Check(!intact.scene.Clear(a,b),"other matches unchanged");
    checkRoutes(opened.end);
    State severe{1964};
    for(int n=-4;n<=4;++n)
    {
        auto hit=Resolve(severe,{Source::Dive,{n*Width,-13.,6.62},Up});
        severe=hit.end;
        severe=Resolve(severe,{Source::Dive,{n*Width,-13.,3.32},Up}).end;
    }
    checkRoutes(severe);
    auto mound=after(severe);
    int pass=0,covered=0,climbed=0;
    HouseTrial test;
    SightLines moundOnly;
    moundOnly.Build(Debris(severe).main);
    for(double x=-5.64;x<6.08;x+=.25)
    {
        Man player;
        player.pos={x,-7.83,0.};
        Equip(player,0);
        Input step;
        step.forward=1.;step.yaw=-Pi*.5;
        double top=0.;
        bool cover=false;
        for(int k=0;k<210;++k)
        {
            step.tap=k==25||k==95?ToggleProne:0;
            Prepare(player,0,step);
            Locomotion(player,0,mound,step,false);
            test.Support(player,mound.floor);
            if(k>43&&k<95&&player.Down()&&player.grounded)
            {
                Vec incoming{x,-18.,1.62};
                if(!moundOnly.Clear(player.Eye(),incoming) && moundOnly.Clear(player.pos+Up*1.62,incoming))cover=true;
            }
            top=std::max(top,player.pos.z);
        }
        if(cover)++covered;
        if(top>.89)++climbed;
        if(player.pos.y<-14.)++pass;
        else std::cout<<"snag x="<<x<<" at y="<<player.pos.y<<" z="<<player.pos.z<<" top="<<top<<"\n";
    }
    std::cout<<"Scree test links "<<pass<<" climbed "<<climbed<<" with low cover "<<covered<<"\n";
    Check(pass==47 && climbed>0 && covered>0,"walkable banks give prone cover");
    {
        Match session(pristine);
        HouseTrial run;
        run.Begin(session,14,false);
        auto& man=session.state.men[0];
        auto& bystander=session.state.men[2];
        auto& under=session.state.men[1];
        auto& safe=session.state.men[3];
        man.pos={5.49,-3.,0.};
        auto point=Pose(man,0).head+Up*.866;
        run.bricks={{point,-Up*4.,.113,0}};
        for(int n=0;n<10;++n)run.MoveBricks(session);
        const int wounded=man.hp;
        Check(wounded<100 && wounded>0 && run.injuries==1,"one light debris injury");
        run.bricks={{point,-Up*4.,.113,0}};
        for(int n=0;n<10;++n)run.MoveBricks(session);
        Check(man.hp<wounded && run.injuries==1,"two hits still one injured soldier");
        Orders aid{};
        aid[0].held=Dress;
        for(int n=0;n<156;++n)session.Advance(aid,&run);
        Check(man.hp>wounded && !man.dressing,"bandage rubble wound");
        bystander.pos={9.15,-17.71,0.};
        under.pos={5.31,-13.63,0.};
        safe.pos={5.31,-17.71,0.};
        Check(run.Arm(bomb),"air strike ordered");
        Check(!run.injuries && !run.buried,"new order clears the casualty report");
        Check(!run.Arm(bag),"no overlapping charges");
        for(int n=0;n<HouseTrial::Lead+90;++n)session.Advance({},&run);
        std::cout<<"Damage trial: chips "<<wounded<<" healed "<<man.hp<<" / buried "<<under.hp<<" / sheltered "<<safe.hp<<"\n";
        Check(!under.Alive() && session.state.stats[1].deaths==1,"full collapse fatal once");
        Check(safe.hp==100&&bystander.hp==100,"sheltered corridor survives");
        run.Begin(session,1,true);
        session.Attendance((1<<Players)-1);
        run.house.owner=0;run.house.taking=1;run.house.ticks=Occupation::Hold-1;
        session.state.clock=TickTime;
        session.state.men[1].pos={0.,-17.45,0.};
        session.Advance({},&run);
        Check(session.state.phase==Victory && session.state.winner==1,"final tick steals the house");
        run.Begin(session,3,true);
        session.Attendance(63);
        session.state.clock=TickTime;
        session.Advance({},&run);
        Check(session.state.phase==Overtime,"neutral at whistle continues");
        session.state.men[2].pos={0.,-17.45,0.};
        for(int n=0;n<Occupation::Hold;++n)session.Advance({},&run);
        Check(session.state.phase==Victory && session.state.winner==0,"overtime capture ends match");
    }
    {
        auto district=after({});
        Match game(district);
        HouseTrial run;
        run.Begin(game,14,true);
        game.Attendance(0);
        auto first=std::array<int,2>{-1,-1};
        int flips=0,owner=-1,casualties=0;
        std::vector<StepChange> stages;
        size_t next=0;
        for(int n=0;n<(RoundTime+120)*TickRate && game.state.phase!=Victory;++n)
        {
            if(n==TickRate*33)
            {
                Check(!run.Arm(bomb,2),"non-leader cannot request a plane");
                Check(run.Arm(bomb,0),"one air order");
                stages=run.failure.Timeline();
            }
            if(run.busy && next<stages.size() && run.elapsed+1==stages[next].tick)
            {
                const auto& frame=stages[next++];
                Works cut=street;
                shell.Assemble(cut,frame.walls,Debris(frame.ground));
                district=Arena{};
                district.Build(cut);
                run.Replan(game);
            }
            if(n==TickRate*60)Check(!run.Arm(bomb,0),"one plane in combat");
            game.Advance({},&run);
            if(owner!=run.house.owner){++flips;owner=run.house.owner;}
            for(int i=0;i<2;++i)if(first[i]<0 && run.house.bodies[i])first[i]=n;
            for(auto& event:game.events)if(event.what==Kind::Knockout)++casualties;
        }
        std::cout<<"Bot battle arrivals "<<first[0]*TickTime<<" s / "<<first[1]*TickTime
            <<" s, ownership changes "<<flips<<", losses "<<casualties<<", winner "<<game.state.winner
            <<", round "<<game.state.tick*TickTime<<" s\n";
        Check(first[0]>=0 && first[1]>=0,"both teams reach house");
        Check(next>1 && next==stages.size(),"complete staged live collision");
        Check(game.state.phase==Victory && game.state.winner==run.house.owner &&
            run.house.owner>=0 && game.state.tick>=RoundTime*TickRate,"full live round with destruction");
        Check(game.state.carrier==-1 && game.state.teams[0].score==0 && game.state.teams[1].score==0,
            "no Dispatch deliveries in house mode");
    }
    for(unsigned i:{1,2,3,4,5,9,13,109})
    {
        const auto f=Resolve({i},bomb);
        checkRoutes(f.end);
        auto chunks=shell.Fragments(f);
        Check(!chunks.empty() && chunks.size()<=6*size_t(std::popcount(f.changed)),"bounded debris");
        for(const auto& c:chunks)
            Check(c.skin.indices.size()>=3 && std::isfinite(c.pivot.Sq()),"finite fracture");
    }
    std::cout<<"Elapsed "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count()<<"s. Errors "<<faults<<"\n";
    return faults?1:0;
}

// Two unopposed runs catch detours. In fights, cap each arrival at 35 s
// so an entire squad that never reaches the house still affects the mean.
int Openings()
{
    Works homes;
    homes.collapseSite=true;
    homes.Build(Tenements);
    Arena field;
    field.Build(homes);
    constexpr int cutoff=35*TickRate,rounds=96;
    int first[2]{},timeout[2]{},peace[2]{},clear=0;
    double arrivals[2]{};
    for(int seed=-2;seed<rounds;++seed)
    {
        Match game(field);
        HouseTrial run;
        run.Begin(game,1923u+17671u*std::max(seed,0),true);
        game.Attendance(0);
        if(seed==-2)
        {
            for(int i=0;i<Players;++i)
                Check(game.state.InHome(i) && game.state.men[i].Safe(),"spawn protected");
            for(int i=0;i<Players;i+=2)for(int j=1;j<Players;j+=2)
                clear+=field.scene.Clear(game.state.men[i].Eye(),game.state.men[j].Eye());
        }
        if(seed<0)
        {
            for(int i=0;i<Players;++i)
                if(Team(i)!=seed+2){game.state.men[i].hp=0;game.state.men[i].knocked=100.;}
        }
        std::array<int,2> at{cutoff,cutoff};
        for(int n=1;n<=cutoff && std::max(at[0],at[1])==cutoff;++n)
        {
            game.Advance({},&run);
            if(seed<0 && run.house.bodies[seed+2]){peace[seed+2]=n;break;}
            for(int t=0;t<2;++t)if(run.house.bodies[t]&&at[t]==cutoff)at[t]=n;
        }
        if(seed<0)continue;
        for(int i=0;i<2;++i)
        {
            arrivals[i]+=at[i]*TickTime;
            first[i]+=at[i]<at[i^1];
            timeout[i]+=at[i]==cutoff;
        }
    }
    std::cout<<"Twin Houses. Clear spawn pairs "<<clear<<"/9, quiet "<<peace[0]*TickTime
        <<"/"<<peace[1]*TickTime<<" s, contested "<<arrivals[0]/rounds<<"/"<<arrivals[1]/rounds
        <<" s, first "<<first[0]<<"/"<<first[1]<<" in "<<rounds<<" trials, timeouts "
        <<timeout[0]<<"/"<<timeout[1]<<"\n";
    Check(clear==0,"no direct spawn sightlines");
    Check(peace[0] && peace[1] && std::abs(peace[0]-peace[1])*TickTime<.6,"comparable sprint times");
    Check(std::min(first[0],first[1])>=rounds/4,"each squad can take the initiative");
    Check(std::max(timeout[0],timeout[1])<rounds/5,"no stranded squad");
    return faults?1:0;
}
