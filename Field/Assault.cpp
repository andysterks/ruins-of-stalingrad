#include "HouseStage.h"
#include <iostream>

using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;
namespace
{
int faults=0;
void Expect(bool ok,const char* name)
{
    if(!ok){std::cerr<<"FAIL "<<name<<'\n';++faults;}
}
void Doors(Arena& map,House h)
{
    const auto local=[&](Vec p){return Orient(h,p);};
    const auto field=Structures(19);
    const auto probe=[&](Vec eye,Vec aim,Row row,const char* label){
        Target mark;
        const bool ok=Select(map,field,Source::Charge,local(eye),local(aim),mark);
        if(!ok || mark.side!=h || !OnBuilding(h,mark.point) || RowAt(local(mark.point).y)!=row)
        {
            const auto p=local(mark.point);
            std::cerr<<"  "<<label<<" hit "<<ok<<" at "<<p.x<<","<<p.y<<","<<p.z<<"\n";
            Expect(false,label);
        }
        const auto f=Resolve(field[h],mark);
        Expect(f.cuts.empty(),"charges never cut the road");
        Expect(f.changed.any(),label);
        for(int k=0;k<Amount;++k)if(f.changed[k])Expect(RowOf(k)==row,"damage stays in the selected row");
        return mark;
    };
    const auto back=probe({1.4,-24.14,1.55},East,Rear,"back wall charge");
    const auto end=probe({19.75,-14.68,1.47},-North,Street,"gable charge");
    probe({3.24,-14.8,1.34},North,Street,"inside partition");
    probe({3.24,-21.9,Height+1.36},North,Rear,"rear upstairs partition");
    const auto upper=probe({-.52,-17.93,Height+1.57},-Up,Hall,"upstairs floor");
    const auto floor=probe({-.52,-17.93,1.6},-Up,Hall,"hall floor");
    const auto top=probe({-.52,-17.93,1.6},Up,Hall,"underside of ceiling");
    const auto rearFloor=probe({.35,-21.6,1.54},-Up,Rear,"rear inside");
    Expect(Resolve(field[h],back).New(0,Lower,Rear),"rear charge opens lower wall");
    Expect(Resolve(field[h],end).New(4,Lower),"gable at end bay");
    for(const auto& m:{top,upper,floor})
        Expect(Resolve(field[h],m).New(0,Deck,Hall),"hall floor breaks");
    Expect(Resolve(field[h],rearFloor).New(0,Lower,Rear),"inside the rear room");
    const Vec passage=local({-.52,-17.93,1.6});
    Target air;
    Expect(!OpenSky(map,passage),"roof overhead");
    for(const auto type:{Source::Pass,Source::Dive})
    {
        Expect(!Select(map,field,type,passage,-Up,air),"cannot call through roof");
        const Vec garden=local({1.4,-27.33,1.66});
        Expect(OpenSky(map,garden),"garden is open sky");
        Expect(Select(map,field,type,garden,local({0.,1.,.39}),air) &&
            air.side==h && RowAt(local(air.order).y)==Rear,"call from behind");
        if(type==Source::Dive)
        {
            auto hit=Resolve(field[h],air);
            Expect(hit.changed.any() && hit.New(0,Roof,Rear) && !hit.New(0,Roof),"dive hits back rooms");
        }
        Expect(Select(map,field,type,local({21.54,-14.1,1.64}),local({-1.,0.,.34}),air)
            && air.side==h,"call from side");
        Expect(Select(map,field,type,local({3.1,-4.,1.65}),-Up,air),"ground beyond a house");
    }
    Match game(map);
    HouseTrial run;
    run.Begin(game,19,false);
    auto& lead=game.state.men[0];
    lead.pos=passage.Flat();
    lead.grounded=true;
    for(int k=0;k<Planting::Duration;++k)
        Expect(run.Plant(game,0,-Up)==(k+1==Planting::Duration?Placement::Ready:Placement::Working),"real indoor hold");
    Expect(run.Arm(run.planting[0].mark,0),"arm on the floor");
    Expect(run.elapsed==-5*TickRate,"separate fuse");
    const auto under=run.failure;
    Expect(under.New(0,Deck,Hall) && under.Crushes(passage.Flat(),24+under.detaches[Id(0,Deck,Hall)]) &&
        !under.Crushes(local({0.,-13.99,0.}),24+under.detaches[Id(0,Deck,Hall)]),"interior collapse localized");
}

void Counters(Arena& map,House h)
{
    const auto loc=[&](Vec p){return Orient(h,p);};
    for(int team:{0,1})
    {
        for(bool pilot:{false,true})
        {
            Match game(map);
            HouseTrial run;
            run.Begin(game,h==West17?14:8,true);
            Expect(run.house.goal==h,"test goal drawn");
            const int who=team+(pilot?0:2);
            game.Attendance(63^(1<<who));
            auto& p=game.state.men[who];
            const auto post=pilot?Vec{6.28,-1.36,0.}:Vec{5.31,-8.41,0.};
            p.pos=loc(post);
            p.protection=0.;
            p.yaw=loc(-East).Heading();
            game.state.tick=43*TickRate;
            for(int k=0;k<3;++k)game.Advance({},&run);
            Expect(run.sapper.slot<0,"no demolition while neutral");
            run.house.owner=run.defending=team;
            game.Advance({},&run);
            Expect(run.sapper.slot<0,"do not target own house");
            run.house.owner=run.defending=1-team;
            run.since=11*TickRate;
            bool injury=false;
            int consecutive=0;
            for(int j=0;j<34*TickRate&&!run.busy;++j)
            {
                const int holding=run.planting[who].ticks;
                if(holding==135&&!injury)
                {
                    injury=true;
                    p.hp-=11;p.lastHit=0.;
                    game.Advance({},&run);
                    Expect(!run.planting[who].ticks && !run.busy && !run.chargeUsed[who],"bot cancels on hit");
                    continue;
                }
                consecutive=holding;
                game.Advance({},&run);
            }
            std::cout<<"House "<<Number(h)<<" "<<Names[who]<<" at "<<game.state.tick*TickTime<<" s orders "<<run.orders<<"\n";
            Expect(run.busy && run.author==who && run.target.side==h,"attack held building");
            if(!run.busy)continue;
            if(pilot)
            {
                Expect(run.sortieUsed[team] && !run.sortieUsed[1-team] && !run.chargeUsed[who],"independent sortie stock");
                Expect(run.target.source==(team?Source::Pass:Source::Dive),"faction aircraft");
            }
            else
            {
                Expect(injury && consecutive==Planting::Duration-1,"fresh five-second hold after damage");
                Expect(run.chargeUsed[who] && !run.chargeUsed[team] && !run.sortieUsed[team],"does not take leader's equipment");
                Expect(run.elapsed==-HouseTrial::Fuse,"AI same fuse");
                const auto mark=run.target;
                while(run.elapsed<0)game.Advance({},&run);
                Expect((mark.point-p.pos).FlatSq()>Square(4.) && p.Alive(),"worker leaves the blast radius");
            }
        }
    }

    // Attacking captains may call only from uncovered positions, even
    // with unobstructed sight to the courtyard from a window.
    Match game(map);
    HouseTrial run;
    run.Begin(game,19,true);
    auto& lead=game.state.men[0];
    game.Attendance(62);
    run.house.owner=run.defending=1;
    game.state.tick=90*TickRate;
    lead.pos=loc({-.32,-17.84,0.});
    lead.protection=0.;
    game.Advance({},&run);
    Expect(run.sapper.slot<0 && !run.orders,"AI respects overhead cover");
}

void Scars(const Works& block,const Structure& shell,Arena& stage)
{
    Target mark;
    const Vec center{-4.66,-3.32,0.};
    Expect(Select(stage,{},Source::Dive,center+Vec{0.,6.08,1.67},Vec{0.,-6.08,-1.67},mark),"Stuka directed at paving");
    Expect((mark.point-center).FlatSq()<.39,"direct hit tracks crosshair on ground");
    Expect(Select(stage,{},Source::Charge,center+Up*1.54,-Up,mark) && !OnBuilding(mark.side,mark.point),"paving charge");
    Expect(Resolve({},mark).cuts.empty(),"no huge crater from a satchel");
    const Target dive{Source::Dive,center,Up,center,West17};
    const auto f=Resolve({},dive);
    const auto changes=f.Timeline();
    Expect(f.changed.none() && f.cuts.size()==1 && changes.size()==1 && changes.front().tick==0 &&
        changes.front().paving && f.cuts[0].radius>=4.5,"large Stuka crater cuts on impact");
    for(int i=0;i<2;++i)
    {
        const auto home=Block(Tenements,true).Home(i);
        Expect(Resolve({},{Source::Dive,home,Up,home,SideOf(home)}).cuts.empty(),"spawn foundation preserved");
    }
    Expect(Resolve({},{Source::Dive,{0.,-11.11,0.},Up}).cuts.size()==1,"miss just in front is still a crater");
    Target pass{Source::Pass,{-12.,3.42,.015},Up,{},East16};
    pass.tail={Vec{-8.,3.42,.155},Vec{-4.,3.42,.05},Vec{-.83,3.42,.03}};
    const auto small=Resolve({},pass);
    const auto frames=small.Timeline();
    Expect(small.changed.none() && small.cuts.size()==4 && frames.size()==4,"four individual misses");
    for(int k=0;k<int(frames.size());++k)
        Expect(frames[k].tick==k*Interval && frames[k].paving && small.cuts[k].radius>=3.,"only dig at each arrival");
    HouseTrial trial;
    Match game(stage);
    trial.Begin(game,19,false);
    // The crater opens under two soldiers on the same tick. The earlier
    // hit should earn an assist, the friendly casualty never earns a kill.
    game.state.men[1].pos=center+North*.62;
    game.state.men[2].pos=center-North*.62;
    trial.author=2;
    trial.bricks={{Pose(game.state.men[1],1).head+Up*.86,-Up*4.,.113,0}};
    for(int n=0;n<10;++n)trial.MoveBricks(game);
    Expect(game.state.men[1].hp>0 && game.state.men[1].hp<100,"debris tags the enemy before impact");
    Expect(trial.Arm(dive),"Stuka order on open street");
    HouseStage timeline;
    while(trial.busy)
    {
        timeline.Update(game,trial,stage,block,shell);
        if(trial.elapsed< -1)Expect(trial.craters.empty() && !timeline.applied,"no precut");
        game.Advance({},&trial);
    }
    Expect(timeline.applied==1 && trial.craters.size()==1,"Stuka crater persists");
    const auto& stats=game.state.stats;
    Expect(stats[0].kills==1 && stats[2].assists==1 && stats[1].deaths==1 &&
        stats[2].deaths==1 && !stats[2].kills && trial.buried==2,"credit one enemy kill, one assist and both casualties");
    const auto height=[&](Vec p){return stage.floor.Room(p,1.,.16).floor;};
    auto pos=center;
    pos.z=height(pos);
    std::cout<<"Pit floor "<<pos.z<<" m";
    Expect(pos.z< -1.44 && pos.z> -1.75,"standing floor in pit");
    Impact hit{5.};
    Expect(stage.scene.Ray(center+Up*2.,-Up,hit) && hit.range>3.4,"rays penetrate old street");
    int ways=0,conceal=0,tilts=0,visibility=0;
    for(int j=0;j<36;++j)
    {
        Vec d=Direction(j*Pi/18.);
        Vec rim=center+d*4.62;
        const double eye=height(rim);
        if(eye<.12)continue;
        Vec away=center+d*6.63;
        away.z=height(away);
        if(!stage.floor.Path(away,pos) || !stage.floor.Path(pos,away))continue;
        ++ways;
        // The lip breaks the sightline from across the lane. A soldier
        // standing right on the bank can still see down into the bowl.
        const Vec watch=center+d*13.5+Up*1.58;
        if(stage.scene.Clear(watch,center+Up*1.58))
        {
            ++visibility;
            if(!stage.scene.Clear(watch,pos+Up*.38))++conceal;
        }
        Man p;
        p.stance=Prone;p.grounded=true;p.height=FlatHeight;
        p.pos=center+d*3.18;p.pos.z=height(p.pos);
        p.yaw=d.Heading();
        trial.Support(p,stage.floor);
        if(std::abs(p.support.head-p.support.hip)>.1)++tilts;
    }
    std::cout<<" clear views "<<visibility<<" routes "<<ways<<" cover "<<conceal<<" sloped prone "<<tilts<<"\n";
    Expect(ways>=18 && visibility>=12 && conceal==visibility && tilts>=16,"walk in and out, prone and take cover");
    Expect(stage.walk.Find(pos,.88,stage.walk.Largest)>=0,"navigation goes through crater");
    Expect(trial.Arm(pass),"next strike follows an earlier crater");
    while(trial.busy)
    {
        timeline.Update(game,trial,stage,block,shell);
        game.Advance({},&trial);
        if(trial.elapsed>=0 && trial.elapsed<=3*Interval)
            Expect(int(trial.craters.size())==2+trial.elapsed/Interval,"later bombs stay in flight");
    }
    Expect(timeline.applied==5 && trial.craters.size()==5 && std::abs(height(center)-pos.z)<.07,"earlier crater preserved");
    for(int i=0;i<4;++i)
    {
        const auto point=pass.At(i);
        const auto levels=stage.floor.Levels(point.x,point.y);
        Expect(levels.size()==1 && levels.front()<-.29,"no extra solid layer over a broken track");
        Expect(height(point)<-.29,"track interrupted at each crater");
    }
    Impact rail{6.};
    Expect(stage.scene.Ray(pass.point+Up*1.84,-Up,rail) && rail.range>2.59,"no floating rail");
    // Swap a house after two street strikes. The pit under the player,
    // the obstruction in the sight grid and both houses are independent.
    Target after;
    Expect(Select(stage,trial.structures,Source::Dive,{5.49,-2.,1.62},Unit({0.,-1.,.17}),after) &&
        after.side==West17 && trial.Arm(after),"strike after damaged pavement");
    while(trial.busy)
    {
        timeline.Update(game,trial,stage,block,shell);
        game.Advance({},&trial);
    }
    Expect(trial.craters.size()==5 && height(center)<-1.44 && trial.structures[West17].lost.any() &&
        !trial.structures[East16].lost.any(),"house collapse preserves the previous road");
    for(int i=0;i<Players;++i)
    {
        game.state.stats[i]={3,2,0,1};
        trial.chargeUsed[i]=true;
        trial.sortieUsed[Team(i)]=true;
    }
    trial.Begin(game,11,false);
    Expect(trial.craters.empty() && trial.orders==0,"fresh ground on reset");
    for(int i=0;i<Players;++i)
    {
        const auto& line=game.state.stats[i];
        Expect(!line.kills && !line.deaths && !line.assists,"reset clears squad report");
        Expect(!trial.chargeUsed[i] && !trial.sortieUsed[Team(i)],"fresh stock on both sides");
    }
}
}
int Assault()
{
    Works street;
    street.collapseSite=true;
    street.Build(Tenements);
    Structure shell;
    shell.Split(street);
    Arena district;
    {
        auto main=street;
        shell.Assemble(main,{},{});
        district.Build(main);
    }
    for(auto house:Both){Doors(district,house);Counters(district,house);}
    Scars(street,shell,district);
    std::cout<<"Free placement and craters. Errors "<<faults<<"\n";
    return faults?1:0;
}
