#include "Play/Match.h"
#include <array>
#include <iostream>

// Reuse the first 200 seeds per district from the flanks set. The drill
// measures returns to play, not a second sample of match results.
namespace
{
using namespace Volga;
using namespace Volga::Play;
constexpr int Limit=5*TickRate;
struct Life
{
    int death=-1,returned=-1,location=-1;
    bool hit=false,fired=false;
};
struct Count
{
    int total=0,complete=0,censored=0,earlyHit=0,earlyLoss=0,withoutFiring=0;
};
bool Report(const char* map,const std::array<Count,2>& numbers)
{
    for(int i=0;i<2;++i)
    {
        const Count& c=numbers[i];
        std::cout<<map<<(i?" relay":" home")<<" total="<<c.total
            <<" fiveSeconds="<<c.complete<<" shortRound="<<c.censored
            <<" hit="<<c.earlyHit<<" death="<<c.earlyLoss
            <<" beforeFire="<<c.withoutFiring<<std::endl;
        if(!c.complete || c.complete+c.censored!=c.total || c.earlyLoss>c.earlyHit)return false;
    }
    return true;
}
// Sample plausible firing positions against the two sheltered doorways.
// This tests the actual triangular shot mesh including upper floors.
// It is a visibility sample, not a proof about every aim or movement.
bool Sightlines(const Arena& stage,int team)
{
    const auto& map=stage.Info();
    int points=0,one=0,both=0,central=0;
    for(const auto& node:stage.walk.nodes)
    {
        if(node.island!=stage.walk.Largest || Protected(stage,node.p,HomeRadius+.42))continue;
        ++points;
        bool left=false,right=false;
        for(const double height:{FullHeight,LowHeight,FlatHeight})
        {
            Man observer;
            observer.pos=node.p;
            observer.height=height;
            auto visible=[&](double side)
            {
                const auto target=map.Exit(team,side)+Up*1.44;
                observer.yaw=(target-observer.pos).Heading();
                return stage.scene.Clear(observer.Eye(),target);
            };
            left=left || visible(-2.15);
            right=right || visible(2.15);
            if(left && right)break;
        }
        if(left||right)++one;
        if(left && right)
        {
            ++both;
            if((node.p-map.Home(team)).FlatSq()>Square(15.))++central;
        }
    }
    std::cout<<map.name<<" shelter "<<team<<" sampled="<<points<<" either="<<one
        <<" both="<<both<<" bothBeyond15m="<<central<<std::endl;
    return points && one;
}
bool Study(Match& match,int district,uint32_t seed,std::array<Count,2>& local,std::array<Count,2>& all)
{
    match.Begin(seed,0,0.);
    const Round& state=match.state;
    std::array<Life,Players> life;
    auto fail=[&](const char* message,int slot)
    {
        std::cerr<<"FAIL "<<message<<" map="<<district<<" seed="<<seed
            <<" tick="<<state.tick<<" player="<<slot<<std::endl;
        return false;
    };
    while(state.Live() && state.tick<(RoundTime+92)*TickRate)
    {
        match.Advance({});
        const int now=int(state.tick);
        for(const auto& event:match.events)
        {
            if(event.what==Kind::Respawn)
            {
                auto& soldier=life[event.from];
                if(soldier.returned>=0 || soldier.death<0)return fail("return without death",event.from);
                const int elapsed=now-soldier.death;
                const int expected=int((DownTime+ReturnTime)*TickRate+.5);
                if(elapsed<expected || elapsed>expected+1)return fail("return clock",event.from);
                if((event.detail!=0 && event.detail!=1) || state.InHome(event.from)!=(event.detail==0))
                    return fail("wrong spawn",event.from);
                soldier=Life{};
                soldier.returned=now;
                soldier.location=event.detail;
                ++local[event.detail].total;
                ++all[event.detail].total;
            }
            else if(event.what==Kind::Hit)
            {
                if(state.InHome(event.to)||state.men[event.to].Safe())return fail("protected casualty",event.to);
                life[event.to].hit=true;
            }
            else if(event.what==Kind::Knockout)
            {
                auto& soldier=life[event.to];
                if(soldier.death>=0)return fail("double death",event.to);
                soldier.death=now;
            }
            else if(event.what==Kind::Fired || event.what==Kind::Thrown)
            {
                if(state.InHome(event.from))return fail("shelter fire",event.from);
                life[event.from].fired=true;
            }
        }
        for(int i=0;i<Players;++i)
        {
            const auto& man=state.men[i];
            if(man.Alive() && (man.pos-Block(district).Home(1-Team(i))).FlatSq()<Square(HomeRadius))
                return fail("occupied opposing shelter",i);
            auto& p=life[i];
            if(p.returned<0) continue;
            // Count only returns with a full five seconds left in the round.
            // A dead soldier cannot return again in that interval.
            if(now-p.returned>=Limit)
            {
                for(Count* c:{&local[p.location],&all[p.location]})
                {
                    ++c->complete;
                    c->earlyHit+=p.hit;
                    c->earlyLoss+=p.death>=0;
                    c->withoutFiring+=p.death>=0 && !p.fired;
                }
                p.returned=-1;
            }
        }
    }
    for(const auto& p:life) if(p.returned>=0)
    {
        ++local[p.location].censored;
        ++all[p.location].censored;
    }
    return state.phase==Victory;
}
}
int Returns()
{
    std::array<Count,2> all{};
    for(int district=0;district<DistrictCount;++district)
    {
        Arena stage;
        {Works geometry;geometry.Build(district);stage.Build(geometry);}
        for(int t:{0,1}) if(!Sightlines(stage,t))return 1;
        Match match(stage);
        std::array<Count,2> local{};
        for(int j=0;j<200;++j)
        {
            const uint32_t seed=415707119u+uint32_t(j+district*630)*90121u;
            if(!Study(match,district,seed,local,all))return 1;
        }
        if(!Report(stage.Info().name,local))return 1;
    }
    return Report("ALL",all)?0:1;
}
