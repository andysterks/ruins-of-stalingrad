#pragma once
#include "Play/Match.h"
#include "Play/Breakage.h"

namespace Volga::Play
{
// A local, opt-in scenario. Network matches never receive a trial or mutate a
// shared district. The normal Match still owns soldiers, gear, shots and aid.
struct Brick
{
    Vec pos,velocity;
    double size=.125;
    int launch=0;
    bool spent=false;
};
struct Occupation
{
    int owner=-1,taking=-1,ticks=0;
    int bodies[2]{};
    static constexpr int Hold=8*TickRate;
    void Sample(const Round& state);
};
struct HouseTrial
{
    Breakage::State structure;
    Breakage::Target target;
    Breakage::Failure failure;
    Occupation house;
    std::vector<Brick> bricks;
    int elapsed=0,injuries=0,buried=0,author=0;
    unsigned wounded=0;
    bool live=false,busy=false,sortieUsed=false,chargeUsed=false;
    void Begin(Match& match,uint32_t seed,bool combat,int life=0);
    void Deploy(Match& match,int i) const;
    void Step(Match& match);
    Input Order(Match& match,int i) const;
    void Replan(Match& match) const;
    bool Arm(const Breakage::Target& aim,int from=0);
    void Support(Man& p,const Paving& floor) const;
    static constexpr int Lead=6*TickRate;
    static constexpr int Fuse=5*TickRate;
    double Seconds() const {return elapsed*TickTime;}
    void MoveBricks(Match& match);
private:
    void Blast(Match& match,Vec at,double radius);
    void Harm(Match& match,int slot,int damage,Vec here,Vec dir);
};
}
