#include "Play/Match.h"
#include "Play/Wire.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

// Isolated performance exercise. Room size stays at six. Take the cost of
// all six bot brains as well as the rules, combat and outgoing snapshots.
// Save controller streams for the separate local gateway exercise.
namespace
{
using namespace Volga;
using namespace Volga::Play;
using Clock=std::chrono::steady_clock;
constexpr int Duration=35*TickRate;
int RecordOrders(const Arena& field,const std::string& folder)
{
    Match game(field);
    game.Begin(764u+field.district,0);
    std::ofstream out(folder+"/Orders"+std::to_string(field.district)+".bin",std::ios::binary);
    for(int step=0;step<Duration;++step)
    {
        game.Advance({});
        Wire::Writer packet;
        for(int j=0;j<Players;++j)
        {
            Input sample=game.Thinking(j).last;
            sample.serial=step+1;
            sample.seen=static_cast<uint32_t>(step);
            Wire::Encode(packet,sample);
        }
        if(packet.data.size()!=Players*Wire::InputSize)return 1;
        out.write(reinterpret_cast<const char*>(packet.data.data()),std::streamsize(packet.data.size()));
    }
    return out?0:1;
}
void PackHall(Match& game,unsigned seed)
{
    game.Begin(seed,0,0.);
    const auto& field=game.field;
    game.state.parcel=2;
    const auto bag=game.state.bag=field.Info().pickups[2];
    for(int i=0;i<Players;++i)
    {
        auto& p=game.state.men[i];
        const Vec guess=bag+Vec{(i/2-1)*1.8,Team(i)?4.8:-4.8,0.};
        const int id=field.walk.Find(guess,3.5,field.walk.Largest);
        if(id<0)throw std::runtime_error("Missing floor for crowded drill");
        p.pos=field.walk.nodes[id].p;
        p.yaw=(bag-p.pos).Heading();
        p.protection=0.;
    }
}
void Timed(const std::array<Arena,DistrictCount>& fields,int seats,bool hall)
{
    const int count=(seats+Players-1)/Players;
    std::vector<std::unique_ptr<Match>> games;
    for(int i=0;i<count;++i)
    {
        const auto& field=fields[hall?WorksBlock:i%DistrictCount];
        games.emplace_back(std::make_unique<Match>(field));
        games.back()->Begin(4643u+i*73u,0,0.);
    }
    std::vector<double> ticks;
    int bytes=0,actions=0;
    std::vector<Events> pending(count);
    for(int k=0;k<Duration;++k)
    {
        if(hall && k%250==0)
            for(int i=0;i<count;++i)PackHall(*games[i],4419u+k+i);
        const auto start=Clock::now();
        for(int i=0;i<count;++i)
        {
            auto& game=*games[i];
            game.Advance({});
            auto& history=pending[i];
            history.insert(history.end(),game.events.begin(),game.events.end());
            actions+=int(game.events.size());
            if(k%2)
            {
                Wire::Writer snap;
                Wire::Encode(snap,game.state,{},history);
                bytes+=int(snap.data.size());
                history.clear();
            }
        }
        ticks.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
    }
    std::sort(ticks.begin(),ticks.end());
    const auto pct=[&](int n){return ticks[ticks.size()*n/100];};
    const auto over=ticks.end()-std::lower_bound(ticks.begin(),ticks.end(),1000.*TickTime);
    std::cout<<(hall?"hall  ":"spread")<<" seats="<<seats<<" rooms="<<count<<" simulated="<<count*Players
        <<" ticks="<<ticks.size()<<" events="<<actions<<" tick_ms p50="<<pct(50)<<" p95="<<pct(95)
        <<" p99="<<pct(99)<<" over20ms="<<over<<" bytes/s/player="<<bytes*TickRate/Duration/count<<std::endl;
    if(!actions)throw std::runtime_error("No events in room benchmark");
}
}
int Capacity(const std::string& root)
{
    std::array<Arena,DistrictCount> fields;
    for(int id=0;id<DistrictCount;++id)
    {
        Works site;
        site.Build(id);
        fields[id].Build(site);
        if(RecordOrders(fields[id],root))return 1;
    }
    for(int seats:{6,32,64,100})
    {
        Timed(fields,seats,false);
        Timed(fields,seats,true);
    }
    return 0;
}
