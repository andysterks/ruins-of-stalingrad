#pragma once
#include "Play/Match.h"
#include "Play/Breakage.h"

namespace Volga::Play
{
// One simulation per destructible street. Match owns soldiers, shots and aid.
// Private rooms and local play use the same capture, damage and bot rules.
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
    std::array<Planting,Players> planting{};
    Placement Plant(const Match& match,int slot,Vec aim);
    void Cancel(int slot=0){planting[slot]={};}
    uint32_t seed=1,beforeCount=0;
    Breakage::Houses structures;
    Breakage::Target target;
    Breakage::Failure failure;
    Occupation house;
    std::vector<Brick> bricks;
    Breakage::Craters craters;
    Tram::Mask tram=0;
    // Local tactical state only. A bot can enter a hole, hunker below
    // the rim, then release its stance and rejoin the squad.
    struct Refuge
    {
        Vec spot;
        uint32_t react=0,leave=0,limit=0,retry=0;
        int life=0;
        bool low=false;
    };
    std::array<Refuge,Players> refuge{};
    int elapsed=0,injuries=0,buried=0,author=0;
    unsigned wounded=0;
    bool live=false,busy=false;
    // The two radios have independent stocks and clocks. Both warm up
    // from the start of active play, never during the deployment countdown.
    static constexpr int AirLimit=5,BarrageLimit=3;
    static constexpr int SupportDelay=60*TickRate;
    int flights[2]{},airWait[2]{},barrages[2]{},barrageWait[2]{};
    int AirLeft(int team) const {return AirLimit-flights[team];}
    int WaitSeconds(int team) const {return (airWait[team]+TickRate-1)/TickRate;}
    bool AirReady(int team) const {return !live || (AirLeft(team)>0 && !airWait[team]);}
    int BarrageLeft(int team) const {return BarrageLimit-barrages[team];}
    int BarrageSeconds(int team) const {return (barrageWait[team]+TickRate-1)/TickRate;}
    bool BarrageReady(int team) const {return !live || (BarrageLeft(team)>0 && !barrageWait[team]);}
    bool chargeUsed[Players]{};
    static constexpr int MortarWarning=4*TickRate,ArtilleryWarning=6*TickRate;
    static constexpr int Warning(Breakage::Source s)
    {
        return s==Breakage::Source::Artillery?ArtilleryWarning:MortarWarning;
    }
    unsigned releaseCharge=0; // interrupted holds require a release
    void TakeSeat(int slot);
    void AdvanceRoom(Match& match,Orders inputs);
    // The human leader keeps their own satchel and controls their squad's
    // aircraft. The rifleman carries a second charge on both teams.
    static bool Carries(int slot){return Class(slot)==Leader || Class(slot)==Rifle;}
    int orders=0;
    struct Attempt
    {
        int slot=-1,life=0;
        uint32_t started=0;
        Vec stand,face;
        bool fitting=false,radio=false;
        int aligned=0;
        Breakage::Source aircraft=Breakage::Source::Dive;
    } sapper;
    int defending=-1;
    uint32_t since=0,restUntil[2]{},tryAgain=0;
    int lastBay[2]{99,99};
    // A sighting times out. No access to a hidden defender's position.
    Vec sight[2];
    uint32_t sightUntil[2]{};
    uint32_t warned[Players]{};
    Vec breach;
    int breachedBy=-1;
    uint32_t breachUntil=0;
    void Begin(Match& match,uint32_t roundSeed,bool combat,int life=0);
    void Deploy(Match& match,int i) const;
    void Step(Match& match);
    Input Order(Match& match,int i);
    void Replan(Match& match) const;
    bool Arm(Breakage::Target aim,int from=0);
    void Support(Man& p,const Paving& floor) const;
    static constexpr int Lead=6*TickRate;
    static constexpr int Fuse=5*TickRate;
    double Seconds() const {return elapsed*TickTime;}
    void SeedBricks();
    void MoveBricks(const Arena& field,Match* authority);
    void MoveBricks(Match& match){MoveBricks(match.field,&match);}
private:
    void Assault(Match& match);
    bool SendPlane(Match& match,int team);
    bool SendSapper(Match& match,int team);
    void Withdraw(Match& match);
    void IncomingFire(const Match& match);
    bool TakeCover(Match& match,int slot,Input& input);
    void Blast(Match& match,Vec at,double radius);
    void Harm(Match& match,int slot,int damage,Vec here,Vec dir,double force=0.,int exposed=0);
};
}
