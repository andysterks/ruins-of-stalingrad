#pragma once
#include "StreetSkin.h"
#include "Play/HouseTrial.h"
#include <chrono>
#include <condition_variable>
#include <map>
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
    // Dropping a superseded prediction also cancels its queued work.
    std::shared_ptr<bool> wanted;
};

class StreetWorks
{
    StreetSkin city;
    Arena intact;
    std::mutex gate;
    std::condition_variable_any pending;
    using Clock=std::chrono::steady_clock;
    using Task=std::packaged_task<std::unique_ptr<StreetStage>()>;
    struct Prediction
    {
        std::shared_ptr<StreetSkin::Burst> cache;
        Task build;
    };
    std::multimap<Clock::time_point,Prediction> jobs;
    std::array<std::jthread,2> builders;
    void Build(std::stop_token stop)
    {
        // Different rooms may build in parallel. Predictions sharing a
        // mutable street cache always run one at a time in impact order.
        while(!stop.stop_requested())
        {
            std::unique_lock lock(gate);
            auto next=jobs.end();
            if(!pending.wait(lock,stop,[&]{
                next=std::find_if(jobs.begin(),jobs.end(),[](const auto& entry){
                    const auto& cache=entry.second.cache;
                    return !cache || !cache->building;
                });
                return next!=jobs.end();
            }))return;
            auto job=std::move(next->second);
            jobs.erase(next);
            if(job.cache)job.cache->building=true;
            lock.unlock();
            job.build();
            if(job.cache)
            {
                lock.lock();
                job.cache->building=false;
                lock.unlock();
                pending.notify_one();
            }
        }
    }
public:
    StreetWorks()
    {
        city.Build(intact,{},{},{},0);
        for(auto& builder:builders)builder=std::jthread([this](std::stop_token stop){Build(stop);});
    }
    ~StreetWorks()
    {
        for(auto& builder:builders)builder.request_stop();
        // The jthreads join before any queued jobs, locks or level data die.
    }
    const Arena& Original()const{return intact;}
    StreetJob Prepare(int tick,Breakage::Houses walls,Breakage::Houses ground,Breakage::Craters scars,
        std::weak_ptr<bool> room,Tram::Mask tram=0,std::shared_ptr<StreetSkin::Burst> burst={},int lead=0)
    {
        // An overlapping order can replace a job while its room is still
        // live. Skip stale predictions before building the collision mesh.
        auto wanted=std::make_shared<bool>(true);
        Task work([this,room,keep=std::weak_ptr<bool>(wanted),walls,ground,scars,tram,burst](){
            std::unique_ptr<StreetStage> stage;
            if(room.expired() || keep.expired())return stage;
            Arena arena;
            city.Build(arena,walls,ground,scars,tram,burst.get());
            stage=std::make_unique<StreetStage>();
            stage->floor=arena.floor.Difference(intact.floor);
            stage->walk=std::move(arena.walk);
            stage->scene=std::move(arena.scene);
            return stage;
        });
        StreetJob job{tick,work.get_future(),std::move(wanted)};
        {
            std::lock_guard lock(gate);
            // Match clocks have unrelated origins. Schedule by time left
            // until impact so a long run cannot starve a neighbouring room.
            jobs.emplace(Clock::now()+std::chrono::milliseconds(1000*lead/TickRate),
                Prediction{burst,std::move(work)});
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
    std::deque<StreetFrame> later;
    std::shared_ptr<StreetSkin::Burst> burst;
    void Feed()
    {
        // Two opposing runs can mean eight bombs arrive within a second.
        // Use the approach to prepare them, including when a faster mortar
        // precedes the planes. Keep a bounded window per room.
        while(!later.empty() && jobs.size()<10 &&
            (jobs.empty() || later.front().tick-run.time<=HouseTrial::Lead+TickRate))
        {
            const auto& frame=later.front();
            if(!burst)burst=std::make_shared<StreetSkin::Burst>();
            jobs.push_back(works.Prepare(frame.tick,frame.walls,frame.ground,frame.holes,lifetime,
                frame.tram,burst,frame.tick-run.time));
            later.pop_front();
        }
        if(jobs.empty())burst.reset();
    }
    void Queue(int prior)
    {
        // Preserve any earlier work that is about to land. Only the
        // suffix starting at the next call's first impact can change.
        const int cut=run.FirstImpactAfter(prior);
        while(!jobs.empty() && jobs.back().tick>=cut)jobs.pop_back();
        later.clear();
        for(auto& frame:run.Timeline())
            if(jobs.empty() || frame.tick>jobs.back().tick)later.push_back(std::move(frame));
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
            jobs.clear();later.clear();burst.reset();
            district=works.Original();
        }
        run.Begin(match,seed,true);
        match.Attendance(humans);
        match.state.phase=Muster;
        match.state.clock=4.;
    }
    bool Step(Match& match,const Orders& inputs)
    {
        if(!jobs.empty() && run.time+1>=jobs.front().tick)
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
        if(!later.empty() || (jobs.empty() && burst))Feed();
        const int before=run.orders;
        run.AdvanceRoom(match,inputs);
        if(before!=run.orders)Queue(before);
        return true;
    }
};
}
