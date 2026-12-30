#include "Play/Match.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

using namespace Volga;
using namespace Volga::Play;
namespace
{
struct Count
{
    int rounds=0,time=0,goals=0,draws=0,shots=0,frags=0,kills=0,relays=0,front=0,drops=0,smoke=0,shell=0;
    int wins[2]{},points[2]{},bodies[6]{},moves=0,stuck=0;
    void Add(const Event& e)
    {
        switch(e.what)
        {
        case Kind::Fired:++shots;break;
        case Kind::Thrown:++frags;break;
        case Kind::Knockout:++kills;if(e.from>=0)++bodies[e.from];break;
        case Kind::RelayBuilt:++relays;break;
        case Kind::Respawn:front+=e.detail;break;
        case Kind::Drop:++drops;break;
        case Kind::SupportCalled:if(e.detail==SmokeCall)++smoke;else ++shell;break;
        default:break;
        }
    }
    void Finish(const Round& game)
    {
        ++rounds;
        time+=int(game.tick/TickRate);
        if(game.winner<0)++draws;else ++wins[game.winner];
        for(int i=0;i<2;++i){points[i]+=game.teams[i].score;goals+=game.teams[i].score;}
    }
    void Print() const
    {
        std::cout<<"n="<<rounds<<" wins="<<wins[0]<<"/"<<wins[1]<<"/"<<draws<<" pts="<<points[0]<<"/"<<points[1]
            <<" mean="<<time/rounds<<"s k="<<kills<<" shots="<<shots<<" throws="<<frags<<" relay="<<relays
            <<" forward="<<front<<" smoke="<<smoke<<" HE="<<shell<<" stalled="<<stuck<<"/"<<moves<<" kills=";
        for(int score:bodies)std::cout<<score<<" ";
        std::cout<<std::endl;
    }
};
}
int Simulate(const std::string& test,const std::string& root)
{
    if(test!="spar" && test!="skirmish" && test!="season" && test!="validation" && test!="replicate" && test!="flanks")return 2;
    // A disjoint holdout of 630 per map brings validation + replicate + flanks
    // to 1,000 rounds per district. Record objective handoffs separately so
    // the first race to each satchel can be compared with the actual result.
    const bool flanks=test=="flanks";
    const int reps=flanks?630:test=="spar"?1:test=="skirmish"?6:test=="season"?40:test=="replicate"?250:120;
    using Clock=std::chrono::steady_clock;
    std::vector<double> cpu;
    const auto start=Clock::now();
    Count all;
    // Range at the remembered aim point, including misses that travel
    // farther than the player. Use identical seeds for before/after runs.
    int attempts[3]{},connected[3]{};
    std::ofstream detail(root+"/"+test+".csv",std::ios::binary);
    detail<<"district,round,tick,slot,spawn,x,y,z,hp,kit,ammo,carrier,goalx,goaly,node,end,stuck,target,facing,forward,strafe,visible\n";
    std::ofstream summary(root+"/"+test+"-rounds.csv");
    summary<<"district,seed,first,seconds,winner,score0,score1,kills0,kills1,kills2,kills3,kills4,kills5\n";
    std::ofstream bags;
    if(flanks)
    {
        bags.open(root+"/flanks-handoffs.csv");
        if(!bags)return 1;
        bags<<"district,seed,leg,spawn,release,tick,kind,slot,x,y,z\n";
    }
    for(int district=0;district<DistrictCount;++district)
    {
        Arena world;
        {Works w;w.Build(district);world.Build(w);}
        Match match(world);
        Count city;
        for(int j=0;j<reps;++j)
        {
            const uint32_t seed=flanks?415707119u+uint32_t(j+district*reps)*90121u:
                test=="replicate"?71115487u+uint32_t(j+district*reps)*67433u:
                test=="validation"?35718317u+uint32_t(j)*165757u:2917148u+uint32_t(j)*7919u;
            match.Begin(seed,0,0.);
            const Round& state=match.state;
            const int first=state.parcel;
            Vec past[6]{};
            int leg=0,origin=first;
            uint32_t released=0;
            for(int k=0;k<(RoundTime+92)*TickRate && state.Live();++k)
            {
                auto now=Clock::now();
                match.Advance({});
                cpu.push_back(std::chrono::duration<double,std::micro>(Clock::now()-now).count());
                for(const auto& e:match.events)
                {
                    city.Add(e);all.Add(e);
                    if(e.what==Kind::Fired && e.from>=0)
                    {
                        const auto& b=match.Thinking(e.from);
                        if(b.visible)
                        {
                            const double dist=(b.seen-state.men[e.from].Eye()).Length();
                            const int lane=dist<12.?0:dist<25.?1:2;
                            ++attempts[lane];
                            if(e.to==b.quarry && e.to>=0)++connected[lane];
                        }
                    }
                    if(!flanks)continue;
                    const char* key=nullptr;
                    switch(e.what)
                    {
                    case Kind::NewCase:origin=state.parcel;released=state.tick;break;
                    case Kind::Pack:key="pick";break;
                    case Kind::Drop:key="drop";break;
                    case Kind::Return:key="return";break;
                    case Kind::Filed:key="score";break;
                    default:break;
                    }
                    if(key)bags<<district<<","<<seed<<","<<leg<<","<<origin<<","<<released<<","<<state.tick
                        <<","<<key<<","<<e.from<<","<<e.spot.x<<","<<e.spot.y<<","<<e.spot.z<<"\n";
                    if(e.what==Kind::Filed)++leg;
                }
                if(k%50==0)
                {
                    for(int i=0;i<Players;++i)
                    {
                        const auto& man=state.men[i];
                        const auto& b=match.Thinking(i);
                        const auto& p=man.pos;
                        if(!std::isfinite(p.Sq()) || p.z< -5.){std::cerr<<"FAIL invalid position\n";return 1;}
                        const bool still=(p-past[i]).Sq()<.04;
                        if(man.Alive() && !b.visible && !man.aid && !man.load && !b.duck && (b.goal-p).FlatSq()>4.)
                        {
                            ++city.moves;++all.moves;
                            if(still){++city.stuck;++all.stuck;}
                        }
                        past[i]=p;
                        if(j<6 && man.Alive())detail<<district<<","<<j<<","<<k<<","<<i<<","<<man.spawn<<","<<p.x<<","<<p.y<<","<<p.z
                            <<","<<man.hp<<","<<man.kit<<","<<man.ammo[0]<<","<<state.carrier<<","<<b.goal.x<<","<<b.goal.y<<","
                            <<b.node<<","<<b.way.steps.size()<<","<<b.stuck<<","<<b.quarry<<","<<man.yaw<<","<<b.last.forward<<","<<b.last.strafe<<","<<b.visible<<"\n";
                    }
                }
            }
            if(state.phase!=Victory){std::cerr<<"FAIL no result\n";return 1;}
            city.Finish(state);all.Finish(state);
            summary<<district<<","<<seed<<","<<first<<","<<state.tick/TickRate<<","<<state.winner<<","<<state.teams[0].score<<","<<state.teams[1].score;
            for(auto& stat:state.stats)summary<<","<<stat.kills;
            summary<<"\n";
        }
        std::cout<<world.Info().name<<" ";city.Print();
    }
    std::sort(cpu.begin(),cpu.end());
    std::cout<<"All ";all.Print();
    std::cout<<"Hits on selected target / shots while visible (<12m, 12-25m, 25m+)";
    for(int i=0;i<3;++i)std::cout<<" "<<connected[i]<<"/"<<attempts[i];
    std::cout<<"\n";
    std::cout<<"Tick usec p50 "<<cpu[cpu.size()/2]<<" p95 "<<cpu[cpu.size()*95/100]<<" p99 "<<cpu[cpu.size()*99/100]
        <<" wall "<<std::chrono::duration<double>(Clock::now()-start).count()<<"s\n";
    return 0;
}
