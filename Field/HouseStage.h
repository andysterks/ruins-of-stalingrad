#pragma once
#include "Art/Fracture.h"
#include "Play/HouseTrial.h"

// Mirror the opt-in desktop's timeline before the same fixed tick.
// The tests build synchronously, while the game preloads on worker threads.
struct HouseStage
{
    int order=0,applied=0,missed=0,first=0;
    size_t next=0;
    std::vector<Volga::Breakage::StepChange> stages;
    void Update(Volga::Play::Match& game,Volga::Play::HouseTrial& run,Volga::Play::Arena& district,
        const Volga::Works& street,const Volga::Breakage::Structure& shell)
    {
        if(order!=run.orders)
        {
            if(next!=stages.size())++missed;
            order=run.orders;
            next=0;
            stages=run.failure.Timeline();
        }
        if(!run.busy || next>=stages.size() || run.elapsed+1!=stages[next].tick)return;
        const auto& frame=stages[next++];
        auto cut=street;
        auto walls=run.structures,ground=walls;
        walls[run.target.side]=frame.walls;
        ground[run.target.side]=frame.ground;
        auto paving=run.craters;
        for(const auto& c:run.failure.cuts)if(c.tick==frame.tick)paving.push_back(c);
        shell.Assemble(cut,walls,ground,paving,nullptr,frame.tram);
        district=Volga::Play::Arena{};
        district.Build(cut);
        run.Replan(game);
        ++applied;
        if(order==1)++first;
    }
};
