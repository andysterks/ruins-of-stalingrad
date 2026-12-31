#include "Art/Fracture.h"
#include "HouseStage.h"
#include <bit>
#include <set>
#include <unordered_set>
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
    auto after=[&](Houses homes,bool routes=true){
        Works cut=street;
        shell.Assemble(cut,homes,homes);
        Arena map;
        map.Build(cut,routes);
        return map;
    };
    auto pristine=after({});
    int changed=0;
    for(auto h:Both)for(int i=0;i<180;++i)for(int j=0;j<53;++j)
    {
        const Vec eye=Orient(h,{-17.821+.199*i,-6.,.117+.19*j});
        Impact a,b;
        if(intact.scene.Ray(eye,Orient(h,-East),a)!=pristine.scene.Ray(eye,Orient(h,-East),b)||
            std::abs(a.range-b.range)>.003)
        {
            ++changed;
            if(changed<8)std::cout<<"Mismatch "<<eye.x<<" "<<eye.y<<" "<<eye.z<<" ranges "<<a.range<<" / "<<b.range<<"\n";
        }
    }
    std::cout<<"Original vs segmented street, changed rays "<<changed<<" of 19080\n";
    Check(!changed,"intact views preserved");
    Target bomb,bag,other;
    const Vec lookout{5.49,-2.,1.62};
    const Vec placement{5.49,-10.64,1.62};
    Check(Select(pristine,Structures(1),Source::Dive,lookout,-East,bomb),"select street window");
    Check(Select(pristine,Structures(1),Source::Charge,placement,-East,bag),"place breach charge");
    Check(!Select(pristine,Structures(1),Source::Charge,lookout,-East,other),"satchel needs reach");
    Check(Select(pristine,Structures(1),Source::Dive,Orient(East16,lookout),East,other) &&
        other.side==East16 && bomb.side==West17,"opposite house can be marked");
    Target eastBag;
    Check(Select(pristine,Structures(1),Source::Charge,Orient(East16,placement),East,eastBag)
        && eastBag.side==East16,"breach the other house");
    Check(!Select(pristine,Structures(1),Source::Dive,lookout,Up,eastBag),"no mark in the sky");
    std::cout<<"Target "<<bomb.point.x<<","<<bomb.point.y<<","<<bomb.point.z<<" / charge "<<bag.point.x<<","<<bag.point.y<<","<<bag.point.z<<"\n";
    int lost=0,across=0;
    for(unsigned seed=1;seed<=512;++seed)
    {
        const auto sample=Resolve({seed},bomb);
        lost+=int(sample.changed.count());
        for(int n=-4;n<=4;++n)for(double offset:{-.4,0.,.4})
            across+=int(Resolve({seed},{Source::Dive,{(n+offset)*Width,-13.,6.62},Up}).changed.count());
    }
    std::cout<<"Demo and grid damage "<<lost<<" / "<<across<<", averages "<<lost/512.<<" / "<<across/(512.*27.)<<"\n";
    Report(Resolve({14},bomb));
    // Baselines from 29c3f65 with the same seeds, positions and 45-part mask.
    Check(lost>5409*.62 && lost<5409*.72 && across>128266*.62 && across<128266*.72,
        "about two thirds of previous structural damage at the window and across the block");
    int east=0;
    for(unsigned i=1;i<=10000;++i)
    {
        east+=DrawHouse(i)==East16;
        Check(Structures(i)[East16].seed!=Structures(i)[West17].seed,"independent strength");
    }
    std::cout<<"Draws out of 10000 street rounds, east "<<east<<" west "<<10000-east<<"\n";
    Check(east>=4800 && east<=5200,"balanced objective draw");
    std::unordered_set<Mask> seen;
    int late=0,porch=0,undercut=0;
    for(unsigned i=1;i<=512;++i)
    {
        const auto f=Resolve({i},bomb);
        const auto g=Resolve({i},bomb);
        Check(f.changed==g.changed && f.detaches==g.detaches && f.changed.any(),"deterministic outcome");
        Check(f.At(-1)==0 && f.At(f.last)==f.changed,"failure order");
        Mask previous=0,landed=0;
        int tick=-1;
        const auto stages=f.Timeline();
        for(const auto& stage:stages)
        {
            Check(stage.tick>tick && f.At(stage.tick)==stage.walls.lost,"collision changes follow the fall");
            Check((previous&stage.walls.lost)==previous && (stage.ground.lost&~stage.walls.lost).none(),"no premature rubble");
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
        Check(b.New(1,Lower) && int(b.changed.count())<=5,"contained satchel");
        Check(!f.Crushes({5.4,-17.2,0.},24),"protected corridor");
        Check(!f.Crushes({5.4,13.,0.},24),"no cross-map damage");
        Check(f.Crushes({5.4,-14.,3.32},24),"occupant exposed under falling roof");
    }
    std::cout<<"512 hits: "<<seen.size()<<" unique shapes, "<<late<<" delayed, "<<porch<<" porches, "<<undercut<<" removed lower wall\n";
    Check(seen.size()>=8 && late>0 && undercut>0 && undercut<512,"different structures");
    int onTarget=0,miss=0;
    for(unsigned i=1;i<=10000;++i)
    {
        const auto path=Pattern({i},{});
        const auto repeat=Pattern({i},{});
        bool close=false;
        for(int k=0;k<Drops;++k)
        {
            if(path[k].Length()<=MarkRadius)close=true;
            Check((path[k]-repeat[k]).Sq()==0.,"repeatable scatter");
            if(k)Check(path[k].x>path[k-1].x+3.,"four separate drops");
        }
        if(close)++onTarget;
        else ++miss;
    }
    std::cout<<"Light bomber 10000 passes: "<<onTarget<<" in circle / "<<miss<<" clean misses\n";
    Check(onTarget>=5000&&onTarget<=7500,"area accuracy");
    int clean=0,mixed=0,streetHits=0;
    for(auto h:Both)for(unsigned seed=1;seed<=512;++seed)
    {
        Target light;
        const auto homes=Structures(seed);
        Check(Select(pristine,homes,Source::Pass,Orient(h,lookout),Orient(h,-East),light)
            && light.side==h && light.Count()==4,"four light bombs");
        const auto strike=Resolve(homes[h],light);
        std::array<int,Bays> first;
        first.fill(-1);
        bool offBuilding=true;
        for(int i=0;i<light.Count();++i)if(OnBuilding(h,light.At(i)))
        {
            offBuilding=false;
            if(!OnFront(h,light.At(i)))continue;
            const int bay=Nearest(Orient(h,light.At(i)).x)+RadiusInBays;
            if(first[bay]<0)first[bay]=i*Interval;
        }
        // On a glancing run the first bomb can miss and the last bomb
        // can remove a roof. Each street hit needs a correctly timed hole.
        bool hitStreet=false;
        const auto timeline=strike.Timeline();
        for(int i=0;i<light.Count();++i)
        {
            const auto p=light.At(i);
            const auto hole=std::find_if(strike.cuts.begin(),strike.cuts.end(),[&](const Crater& c){return c.tick==i*Interval;});
            if(OnBuilding(h,p) || p.z>.5)Check(hole==strike.cuts.end(),"building and raised hits leave paving alone");
            if(std::abs(p.x)>20. || std::abs(p.y)>12. || p.z>.2)continue;
            hitStreet=true;
            ++streetHits;
            Check(hole!=strike.cuts.end() && (hole->spot-p).FlatSq()<1.e-6,"hole under the actual street miss");
            Check(std::any_of(timeline.begin(),timeline.end(),[&](const StepChange& step){
                return step.paving && step.tick==i*Interval;
            }),"the road changes on the missed bomb's own tick");
        }
        if(hitStreet && strike.changed.any())++mixed;
        if(offBuilding)++clean;
        Check(!offBuilding||(strike.changed.none() && timeline.size()==strike.cuts.size()),"clear misses leave walls untouched");
        int roofs=0;
        for(int n=-4;n<=4;++n)
        {
            Check(!strike.New(n,Lower)&&!strike.New(n,Deck),"light pass preserves downstairs");
            roofs+=strike.New(n,Roof);
            for(auto layer:{Roof,Room,Balcony})
                if(strike.New(n,layer))
                    Check(first[n+RadiusInBays]>=0 && first[n+RadiusInBays]==strike.detaches[Id(n,layer)],
                        "no damage outside a bomb's bay or before its arrival");
        }
        Check(roofs<=Drops,"bounded light pass");
    }
    Check(clean>0 && clean<1024 && mixed>0,"both complete and partial misses");
    std::cout<<streetHits<<" street impacts, "<<mixed<<" passes hit both road and house\n";
    std::cout<<clean<<" of 1024 light passes missed the entire house\n";
    for(auto h:Both)
    {
        Match session(pristine);
        HouseTrial test;
        test.Begin(session,191,true);
        session.Attendance(63);
        auto& p=session.state.men[0];
        p.pos=Orient(h,{5.49,-10.52,0.});
        p.yaw=Orient(h,-East).Heading();
        p.protection=0.;
        const auto aim=Direction(p.yaw,-.072);
        const auto work=[&](){return test.Plant(session,0,aim);};
        Check(!test.Arm(h==West17?bag:eastBag),"cannot skip the placement delay");
        Check(work()==Placement::Working,"begin five-second hold");
        test.Cancel();
        Check(test.planting[0].ticks==0 && !test.chargeUsed[0],"key release keeps charge");
        work();
        p.hp-=7;
        Check(work()==Placement::Interrupted,"damage interrupts placement");
        work();
        p.pos.x+=.43;
        Check(work()==Placement::Interrupted,"moving cancels placement");
        p.pos.x-=.43;
        work();
        Check(test.Plant(session,0,Up)==Placement::Interrupted,"breaking aim cancels placement");
        work();p.hp=0;
        Check(work()==Placement::Interrupted,"death cancels placement");
        p.hp=100;
        for(int n=1;n<5*TickRate;++n)Check(work()==Placement::Working,"delayed interruption");
        auto& opponent=session.state.men[1];
        opponent.pos=Orient(h,{5.49,-8.02,0.});
        opponent.protection=0.;
        opponent.kit=Secondary;
        Orders shot{};
        shot[0].yaw=shot[1].yaw=p.yaw;
        shot[1].pitch=-.154;
        shot[1].tap=FirePress;
        shot[1].held=HoldTrigger;
        session.Advance(shot,&test);
        Check(p.Alive() && p.hp<100,"enemy pistol lands during final tick");
        Check(work()==Placement::Interrupted && !test.chargeUsed[0] && !test.busy,
            "a hit on the final tick keeps the charge and resets all progress");
        for(int n=1;n<5*TickRate;++n)Check(work()==Placement::Working,"placement duration");
        Check(!test.busy && !test.chargeUsed[0] && !test.Arm(test.planting[0].mark),"no fuse until placement ends");
        Check(work()==Placement::Ready,"five second placement");
        const auto mark=test.planting[0].mark;
        Check(test.Arm(mark) && test.chargeUsed[0] && !test.planting[0].ticks,"commit one satchel");
        p.pos={0.,-2.,0.};
        for(int n=1;n<5*TickRate;++n)test.Step(session);
        Check(!test.structures[h].lost.any() && test.elapsed==-1,"five second fuse remains separate");
        test.Step(session);
        Check(test.elapsed==0 && test.structures[h].lost.any(),"planted satchel detonates");
        for(int n=0;n<400;++n)test.Step(session);
        p.pos=Orient(h,{5.49,-10.52,0.});
        Check(!test.busy && work()==Placement::Invalid && !test.Arm(mark),"no second charge in combat");
    }
    // Reproduce a row of satchels under a still-intact upper storey.
    // Test both planting orders, both buildings and a range of strengths.
    int bridges=0,secondary=0;
    for(auto h:Both)for(int direction:{-1,1})for(unsigned seed=1;seed<=256;++seed)
    {
        State state=Structures(seed)[h];
        for(int i=-1;i<=1;++i)
        {
            const auto charge=Target{Source::Charge,Orient(h,{direction*i*Width,Face,1.1}),Orient(h,East),{},h};
            const auto f=Resolve(state,charge);
            Check(f.New(direction*i,Lower),"charge breaches remaining support");
            state=f.end;
            if(i==-1 && !state.Gone(-direction,Deck))++bridges;
            if(i==0)Check(state.Gone(0,Deck)||state.Gone(-direction,Deck),"no two unsupported rooms stay up");
            for(int n=-1;n<=1;++n)if(f.New(n,Deck))
            {
                Check(state.Gone(n,Room)&&state.Gone(n,Roof),"upper room follows floor");
                const int time=f.detaches[Id(n,Deck)];
                Check(time>=42,"support failure gives warning");
                Check(f.Crushes(Orient(h,{n*Width,-13.9,0.}),time+24),"delayed collapse is lethal below");
                if(n!=direction*i)++secondary;
            }
        }
        Check(state.Gone(0,Deck),"middle of long gap cannot float");
    }
    Check(bridges>0 && secondary>0,"single holes can stand, neighboring rooms can fail");
    std::cout<<"Undercut runs 1024, single bridges "<<bridges<<", neighboring failures "<<secondary<<"\n";
    // Mixed attacks should never restore an older breach or leave a
    // floating storey. Vary the order, the edge of the house and the seed.
    for(auto h:Both)for(unsigned seed=1;seed<=128;++seed)
    {
        auto structure=Structures(seed)[h];
        Random sequence{seed*0x79b37cf5u};
        for(int j=0;j<16;++j)
        {
            const int bay=int(sequence.Unit()*Bays)-RadiusInBays;
            const Vec impact=Orient(h,{Width*bay,Face,j%3==0?6.68:j%3==1?1.34:3.21});
            const Target hit{j%3==0?Source::Dive:Source::Charge,impact,Orient(h,East),{},h};
            const auto f=Resolve(structure,hit);
            Check((structure.lost&f.changed)==0 && (structure.lost|f.changed)==f.end.lost,
                "repeated damage preserves old breaches");
            Check(f.At(f.last)==f.changed,"all follow-up damage is scheduled");
            structure=f.end;
            for(int k=-RadiusInBays;k<=RadiusInBays;++k)
            {
                if(structure.Gone(k,Room))Check(structure.Gone(k,Roof),"no unsupported roof after a sequence");
                if(structure.Gone(k,Deck))Check(structure.Gone(k,Room),"no unsupported wall after a sequence");
                if(!structure.Gone(k,Lower) || structure.Gone(k,Deck))continue;
                const auto bears=[&](int b){return InBlock(b) && !structure.Gone(b,Lower) && !structure.Gone(b,Deck);};
                Check(bears(k-1)||bears(k+1),"remaining span has an anchor");
            }
        }
    }
    auto checkRoutes=[&](State state,House h=West17)
    {
        Houses homes{};
        homes[h]=state;
        auto map=after(homes);
        const auto local=[&](Vec v){return Orient(h,v);};
        for(int sign:{-1,1})
        {
            const auto path=map.walk.Route(map.floor,local({sign*24.,-1.,0.}),local({0.,-17.61,0.}));
            Check(path.found,"enter from either end of line");
            const auto top=map.walk.Route(map.floor,local({0.,-17.61,0.}),local({sign*12.,-17.61,3.32}));
            Check(top.found,"both upstairs corridors remain connected");
        }
        Check(map.floor.Path(local({-16.,-17.94,0.}),local({16.,-17.94,0.})),"ground spine open");
    };
    const Vec a{5.49,-9.71,1.543},b{5.49,-13.74,1.543};
    Check(!pristine.scene.Clear(a,b),"intact masonry stops round");
    Check(!pristine.floor.Path({4.98,-10.,0.},{4.98,-14.,0.}),"intact wall blocks entry");
    const auto opened=Resolve({191u},bag);
    Report(opened);
    auto breach=after({opened.end,State{}});
    Check(breach.scene.Clear(a,b),"charge opens sightline");
    Check(breach.floor.Path({4.98,-10.,0.},{4.98,-14.,0.}),"enter through hole");
    Check(breach.floor.Path({4.98,-14.,0.},{4.98,-10.,0.}),"leave through hole");
    Check(!intact.scene.Clear(a,b),"other matches unchanged");
    checkRoutes(opened.end);
    const auto eastCut=Resolve({191u},eastBag);
    auto two=after({opened.end,eastCut.end});
    Check(!breach.scene.Clear(Orient(East16,a),Orient(East16,b)),"west breach leaves east intact");
    for(auto h:Both)
    {
        const Vec enter=Orient(h,{4.98,-10.,0.}),end=Orient(h,{4.98,-14.,0.});
        Check(two.scene.Clear(Orient(h,a),Orient(h,b)),"both openings pass rounds");
        Check(two.floor.Path(enter,end) && two.floor.Path(end,enter),"both openings pass players");
    }
    // Reproduce the player take. With one side of the bay still standing,
    // the tips of the high bricks must not catch a helmet over the mound.
    for(auto h:Both)
    {
        auto homes=Structures(14);
        homes[h]=State{14};
        Target window;
        const auto spot=[&](double y){return Orient(h,{5.49,y,0.});};
        Check(Select(pristine,homes,Source::Dive,spot(-2.)+Up*1.62,
            Orient(h,Direction(-Pi*.5,.169)),window),"mark window above first pile");
        homes[h]=Resolve(homes[h],window).end;
        Check(homes[h].Gone(1,Deck) && homes[h].Gone(1,Lower),"test window has an open ground floor");
        const auto front=after(homes,false);
        const auto& ground=front.floor;
        auto lane=spot(-7.83),room=spot(-15.75);
        Check(ground.CanStand(lane,FullHeight,2.24) && ground.CanStand(room,FullHeight,2.24),
            "both ends of the opening support a standing player");
        Check(ground.Path(lane,room) && ground.Path(room,lane),"clear the jagged edge in both directions");
        // Stop on the slope, lie prone, stand, then finish the crossing.
        Man player;
        player.pos=lane;
        Equip(player,0);
        Input step;
        step.yaw=h==West17?-Pi*.5:Pi*.5;
        bool downOnBank=false;
        for(int tick=0;tick<215;++tick)
        {
            step.forward=tick<47 || tick>=140?1.:0.;
            step.tap=tick==54 || tick==119?ToggleProne:0;
            Prepare(player,0,step);
            Locomotion(player,0,front,step,false);
            if(player.grounded && player.Down() && player.pos.z>.45)downOnBank=true;
        }
        Check(downOnBank && Orient(h,player.pos).y<-14. && !player.Down(),"stand up on a single breach and walk in");
    }
    State severe{1964};
    for(int n=-4;n<=4;++n)
    {
        auto hit=Resolve(severe,{Source::Dive,{n*Width,-13.,6.62},Up});
        severe=hit.end;
        severe=Resolve(severe,{Source::Dive,{n*Width,-13.,3.32},Up}).end;
    }
    for(auto h:Both)checkRoutes(severe,h);
    auto mound=after({severe,severe});
    for(auto h:Both)
    {
        int pass=0,covered=0,climbed=0;
        HouseTrial test;
        SightLines moundOnly;
        moundOnly.Build(Debris(h,severe).main);
        for(double x=-5.64;x<6.08;x+=.25)
        {
            Man player;
            player.pos=Orient(h,{x,-7.83,0.});
            Equip(player,0);
            Input step;
            step.forward=1.;step.yaw=h==West17?-Pi*.5:Pi*.5;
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
                    Vec incoming=Orient(h,{x,-18.,1.62});
                    if(!moundOnly.Clear(player.Eye(),incoming) && moundOnly.Clear(player.pos+Up*1.62,incoming))cover=true;
                }
                top=std::max(top,player.pos.z);
            }
            if(cover)++covered;
            if(top>.89)++climbed;
            if(Orient(h,player.pos).y<-14.)++pass;
            else std::cout<<"snag x="<<x<<" at y="<<player.pos.y<<" z="<<player.pos.z<<" top="<<top<<"\n";
        }
        std::cout<<"House "<<Number(h)<<" scree test links "<<pass<<" climbed "<<climbed<<" with low cover "<<covered<<"\n";
        Check(pass==47 && climbed>0 && covered>0,"walkable banks give prone cover");
    }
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
        for(int n=0;n<HouseTrial::Lead+90;++n)
        {
            session.Advance({},&run);
            Check(run.structures[bomb.side].lost==run.failure.At(run.elapsed),"the next room stays until its own fall");
        }
        std::cout<<"Damage trial: chips "<<wounded<<" healed "<<man.hp<<" / buried "<<under.hp<<" / sheltered "<<safe.hp<<"\n";
        Check(!under.Alive() && session.state.stats[1].deaths==1,"full collapse fatal once");
        Check(safe.hp==100&&bystander.hp==100,"sheltered corridor survives");
        for(unsigned seed:{1u,7u})
        {
            run.Begin(session,seed,true);
            const auto goal=run.house.goal;
            Check(goal==(seed==1?West17:East16),"house draw obeys scenario seed");
            run.Begin(session,seed+1,true);
            run.Begin(session,seed,true);
            Check(run.house.goal==goal && !run.structures[goal].lost.any(), "round seed reproduces the original objective");
            session.state.men[0].pos=Orient(goal,{0.,17.45,0.});
            run.house.Sample(session.state);
            Check(!run.house.bodies[0],"other building never scores");
            session.Attendance((1<<Players)-1);
            run.house.owner=0;run.house.taking=1;run.house.ticks=Occupation::Hold-1;
            session.state.clock=TickTime;
            session.state.men[1].pos=Orient(goal,{0.,-17.45,0.});
            session.Advance({},&run);
            Check(session.state.phase==Victory && session.state.winner==1,"final tick steals the house");
            run.Begin(session,seed,true);
            session.Attendance(63);
            session.state.clock=TickTime;
            session.Advance({},&run);
            Check(session.state.phase==Overtime,"neutral at whistle continues");
            session.state.men[2].pos=Orient(goal,{0.,-17.45,0.});
            for(int n=0;n<Occupation::Hold;++n)session.Advance({},&run);
            Check(session.state.phase==Victory && session.state.winner==0,"overtime capture ends match");
        }
    }
    for(unsigned seed:{14u,8u})
    {
        auto district=after({});
        Match game(district);
        HouseTrial run;
        run.Begin(game,seed,true);
        const auto objective=run.house.goal;
        const auto& hit=objective==West17?bomb:other;
        game.Attendance(0);
        auto first=std::array<int,2>{-1,-1};
        int flips=0,owner=-1,casualties=0;
        HouseStage film;
        int called=-1;
        for(int n=0;n<(RoundTime+120)*TickRate && game.state.phase!=Victory;++n)
        {
            if(n==TickRate*33)Check(!run.Arm(hit,0),"no plane before warmup");
            if(called<0 && run.AirReady(0) && !run.busy)
            {
                Check(!run.Arm(hit,2),"non-leader cannot request a plane");
                Check(run.Arm(hit,0),"one air order");
                called=n;
            }
            film.Update(game,run,district,street,shell);
            if(n==called+TickRate*27 && called>=0)Check(run.AirLeft(0)==4 && run.WaitSeconds(0)==33 && !run.Arm(hit,0),
                "second aircraft waits for the cooldown");
            game.Advance({},&run);
            if(owner!=run.house.owner){++flips;owner=run.house.owner;}
            for(int i=0;i<2;++i)if(first[i]<0 && run.house.bodies[i])first[i]=n;
            for(auto& event:game.events)if(event.what==Kind::Knockout)++casualties;
        }
        std::cout<<"House "<<Number(objective)<<" bot battle arrivals "<<first[0]*TickTime<<" s / "<<first[1]*TickTime
            <<" s, ownership changes "<<flips<<", losses "<<casualties<<", winner "<<game.state.winner
            <<", round "<<game.state.tick*TickTime<<" s\n";
        Check(called>=60*TickRate && called<=90*TickRate,"first air order after warmup");
        Check(first[0]>=0 && first[1]>=0,"both teams reach house");
        Check(film.first>1 && film.missed==0 && film.next==film.stages.size(),"complete staged live collision");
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
        Check(!chunks.empty() && chunks.size()<=6*size_t(int(f.changed.count())),"bounded debris");
        for(const auto& c:chunks)
            Check(c.skin.indices.size()>=3 && std::isfinite(c.pivot.Sq()),"finite fracture");
    }
    std::cout<<"Elapsed "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count()<<"s. Errors "<<faults<<"\n";
    return faults?1:0;
}

// Two unopposed runs catch detours. In fights, cap each arrival at 35 s
// so an entire squad that never reaches the house still affects the mean.
void OpeningAt(House h)
{
    Works homes;
    homes.collapseSite=true;
    homes.Build(Tenements);
    Arena field;
    field.Build(homes);
    constexpr int cutoff=35*TickRate,rounds=384;
    int first[2]{},timeout[2]{},peace[2]{},clear=0;
    double arrivals[2]{};
    unsigned number=1923u;
    for(int seed=-2;seed<rounds;++seed)
    {
        Match game(field);
        HouseTrial run;
        while(DrawHouse(number)!=h)number+=17671u;
        run.Begin(game,number,true);
        if(seed>=0)number+=17671u;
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
    std::cout<<"House "<<Number(h)<<" clear spawn pairs "<<clear<<"/9, quiet "<<peace[0]*TickTime
        <<"/"<<peace[1]*TickTime<<" s, contested "<<arrivals[0]/rounds<<"/"<<arrivals[1]/rounds
        <<" s, first "<<first[0]<<"/"<<first[1]<<" in "<<rounds<<" trials, timeouts "
        <<timeout[0]<<"/"<<timeout[1]<<"\n";
    Check(clear==0,"no direct spawn sightlines");
    Check(peace[0] && peace[1] && std::abs(peace[0]-peace[1])*TickTime<.6,"comparable sprint times");
    Check(std::min(first[0],first[1])>=rounds/4,"each squad can take the initiative");
    Check(std::max(timeout[0],timeout[1])<rounds/5,"no stranded squad");
}
int Openings()
{
    for(auto h:Both)OpeningAt(h);
    return faults?1:0;
}
