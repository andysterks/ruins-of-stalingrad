#pragma once
#include "StreetSkin.h"
#include "Play/HouseTrial.h"
#include <condition_variable>
#include <deque>
#include <future>
#include <mutex>
#include <thread>

namespace Volga::Field
{
using namespace Volga::Play;

// The five Dispatch arenas never change. Twin Houses needs a writable arena
// per match. Build collision, bullet traces and bot routes off the tick thread
// during the radio approach or fuse. Only the simulation thread swaps them in.
struct StreetStage
{
    Paving::Patch floor;
    SightLines scene;
    Streets walk;
};
struct StreetJob
{
    int tick=0;
    std::future<std::unique_ptr<StreetStage>> result;
};

class StreetWorks
{
    StreetSkin city;
    Arena intact;
    std::mutex gate;
    std::condition_variable pending;
    std::deque<std::packaged_task<std::unique_ptr<StreetStage>()>> jobs;
    bool stopping=false;
    std::thread builder;
    void Build()
    {
        for(;;)
        {
            std::unique_lock lock(gate);
            pending.wait(lock,[&]{return stopping||!jobs.empty();});
            if(stopping)return;
            auto work=std::move(jobs.front());
            jobs.pop_front();
            lock.unlock();
            work();
        }
    }
public:
    StreetWorks()
    {
        city.Build(intact,{},{},{},0);
        builder=std::thread(&StreetWorks::Build,this);
    }
    ~StreetWorks()
    {
        {
            std::lock_guard lock(gate);
            stopping=true;
        }
        pending.notify_one();
        builder.join();
    }
    const Arena& Original()const{return intact;}
    StreetJob Prepare(int tick,Breakage::Houses walls,Breakage::Houses ground,Breakage::Craters scars,
        std::weak_ptr<bool> room,Tram::Mask tram=0,std::shared_ptr<StreetSkin::Burst> burst={})
    {
        // Never read mutable match state from a job. If the room disbands,
        // remaining stages are discarded without delaying the next match.
        std::packaged_task<std::unique_ptr<StreetStage>()> work([this,room,walls,ground,scars,tram,burst](){
            std::unique_ptr<StreetStage> stage;
            if(room.expired())return stage;
            Arena arena;
            city.Build(arena,walls,ground,scars,tram,burst.get());
            stage=std::make_unique<StreetStage>();
            stage->floor=arena.floor.Difference(intact.floor);
            stage->walk=std::move(arena.walk);
            stage->scene=std::move(arena.scene);
            return stage;
        });
        StreetJob job{tick,work.get_future()};
        {
            std::lock_guard lock(gate);
            jobs.push_back(std::move(work));
        }
        pending.notify_one();
        return job;
    }
};

class HouseRoom
{
    StreetWorks& works;
    std::shared_ptr<bool> lifetime=std::make_shared<bool>(true);
    std::deque<StreetJob> jobs;
    std::deque<Breakage::StepChange> later;
    Breakage::Craters scheduled;
    void Feed()
    {
        // A barrage lasts several seconds. Stream it one shell ahead,
        // retaining short bursts as a unit so 140 ms bomb gaps still work.
        std::shared_ptr<StreetSkin::Burst> burst;
        while(!later.empty() && (jobs.empty() || later.front().tick-jobs.front().tick<TickRate ||
            later.front().tick-run.elapsed<=2*TickRate))
        {
            const auto& frame=later.front();
            auto walls=run.structures,ground=walls;
            walls[run.target.side]=frame.walls;
            ground[run.target.side]=frame.ground;
            for(const auto& c:run.failure.cuts)if(c.tick==frame.tick)scheduled.push_back(c);
            if(!burst && later.size()>1)burst=std::make_shared<StreetSkin::Burst>();
            jobs.push_back(works.Prepare(frame.tick,walls,ground,scheduled,lifetime,frame.tram,burst));
            later.pop_front();
        }
    }
    void Queue()
    {
        scheduled=run.craters;
        const auto frames=run.failure.Timeline();
        later.assign(frames.begin(),frames.end());
        Feed();
    }
public:
    Arena district;
    HouseTrial run;
    explicit HouseRoom(StreetWorks& origin):works(origin),district(origin.Original()){}
    void Begin(Match& match,uint32_t seed,int humans)
    {
        if(run.orders)
        {
            lifetime=std::make_shared<bool>(true);
            jobs.clear();later.clear();scheduled.clear();
            district=works.Original();
        }
        run.Begin(match,seed,true);
        match.Attendance(humans);
        match.state.phase=Muster;
        match.state.clock=4.;
    }
    bool Step(Match& match,const Orders& inputs)
    {
        if(!jobs.empty() && run.elapsed+1>=jobs.front().tick)
        {
            auto& future=jobs.front().result;
            // Under unusual load defer just this room. Never cross the
            // impact tick with stale collision or stall an unrelated room.
            if(future.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
            auto stage=future.get();
            jobs.pop_front();
            district.floor.Apply(works.Original().floor,stage->floor);
            district.scene=std::move(stage->scene);
            district.walk=std::move(stage->walk);
            run.Replan(match);
        }
        if(!later.empty())Feed();
        const int before=run.orders;
        run.AdvanceRoom(match,inputs);
        if(before!=run.orders)Queue();
        return true;
    }
};
}
