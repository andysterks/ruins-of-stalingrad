#pragma once
#include "Art/Fracture.h"
#include "Play/HouseTrial.h"

// Mirror the opt-in desktop's timeline before the same fixed tick.
// The tests build synchronously, while the game preloads on worker threads.
struct HouseStage
{
    int order=0,applied=0,missed=0,first=0;
    size_t next=0;
    std::vector<Volga::Play::StreetFrame> stages;
    void Update(Volga::Play::Match& game,Volga::Play::HouseTrial& run,Volga::Play::Arena& district,
        const Volga::Works& street,const Volga::Breakage::Structure& shell)
    {
        if(order!=run.orders)
        {
            if(next!=stages.size() && stages[next].tick<=run.time)++missed;
            order=run.orders;
            next=0;
            stages=run.Timeline();
        }
        if(!run.busy || next>=stages.size() || run.time+1!=stages[next].tick)return;
        const auto& frame=stages[next++];
        auto cut=street;
        shell.Assemble(cut,frame.walls,frame.ground,frame.holes,nullptr,frame.tram);
        district=Volga::Play::Arena{};
        district.Build(cut);
        run.Replan(game);
        ++applied;
        if(order==1)++first;
    }
};
