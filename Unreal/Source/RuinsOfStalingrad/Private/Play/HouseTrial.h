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
    Breakage::House goal=Breakage::West17;
    int owner=-1,taking=-1,ticks=0;
    int bodies[2]{};
    static constexpr int Hold=8*TickRate;
    void Sample(const Round& state);
};
enum class Placement { Invalid, Interrupted, Working, Ready };
struct Planting
{
    Breakage::Target mark;
    Vec position;
    int ticks=0,slot=-1,life=0,health=0;
    static constexpr int Duration=5*TickRate;
};
struct HouseTrial
{
    Planting planting;
    Placement Plant(const Match& match,int slot,Vec aim);
    void Cancel(){planting={};}
    uint32_t seed=1;
    Breakage::Houses structures;
    Breakage::Target target;
    Breakage::Failure failure;
    Occupation house;
    std::vector<Brick> bricks;
    int elapsed=0,injuries=0,buried=0,author=0;
    unsigned wounded=0;
    bool live=false,busy=false,sortieUsed=false,chargeUsed=false;
    void Begin(Match& match,uint32_t roundSeed,bool combat,int life=0);
    void Deploy(Match& match,int i) const;
    void Step(Match& match);
    Input Order(Match& match,int i) const;
    void Replan(Match& match) const;
    bool Arm(Breakage::Target aim,int from=0);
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
