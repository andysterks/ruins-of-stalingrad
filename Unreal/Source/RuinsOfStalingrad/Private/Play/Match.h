#pragma once
#include "Play/Rules.h"

namespace Volga::Play
{
struct HouseTrial;
using Orders=std::array<Input,Players>;
using Formation=std::array<Man,Players>;
struct Brain
{
    Input last;
    int quarry=-1,quarryLife=-1;
    // An unconfirmed glimpse has no location that aiming or orders can use.
    struct Glimpse {int life=-1;double progress=0.,scale=1.;};
    std::array<Glimpse,Players> attention{};
    double scanAge=0.,tracking=0.,orient=0.;
    double scan=0.,reaction=0.,memory=0.,decision=0.,patience=0.,stuck=0.,burst=0.,rest=0.,duck=0.;
    double shotNoise=0.,sweep=0.,think=0.,deploy=0.,dodge=0.,recent=0.,spare=0.,throwTime=0.;
    double errX=0.,errY=0.;
    // A glimpse, a steady sight picture and a trigger pull are distinct.
    // Fresh damage interrupts even a soldier who already knows the target.
    double recovery=0.,brace=0.,pressure=0.,shake=0.,drift=0.,correction=0.;
    Random handling{1u};
    Vec watch,seen,lead,goal,previous,cover,shelter,noise;
    bool visible=false,ambushed=false;
    int task=0,side=1;
    Travel way;
    size_t node=0;
    Random dice{1u};
    Random vision{1u};
    void Reset(uint32_t seed,int slot);
    Input Decide(int slot,const Round& round,const Arena& scene,const Vec* rally=nullptr);
    void Hear(Vec point,int source,int slot,const Round& round,double reach);
private:
    void Scan(int slot,const Round& round,const Arena& scene);
};
class Match
{
public:
    explicit Match(const Arena& scene);
    const Arena& field;
    Round state;
    Events events;
    int humans=0;
    void Begin(uint32_t seed,int players,double intro=4.);
    void Advance(const Orders& orders,HouseTrial* trial=nullptr);
    void Attendance(int mask);
    const Brain& Thinking(int i) const {return crew[i];}
private:
    friend struct TestBed;
    friend struct HouseTrial;
    friend struct HouseStrike;
    void Emit(Event e);
    void Spawn(int i,bool initial);
    void Drop(int i);
    void Parcel();
    void Results(int winner);
    void Use(int i,const Input& cmd);
    void Relay(int i);
    void Mark(int i);
    void SupportOrder(int i);
    void Services();
    void Bullets(int i,const Input& cmd);
    void Throw(int i);
    void Wound(int i,int from,int damage,int part,Vec where,Vec push,double force=0.,int exposed=0);
    int ExposedLimbs(Vec center,const Skeleton& rig) const;
    void Explode(int i,Vec place,bool shell);
    void HarmRelay(int team,int i,int power,Vec at);
    void Deny(int i,Refusal reason);
    Vec DropToGround(Vec pos) const;
    Random dice{73};
    std::array<Brain,Players> crew;
    std::array<Formation,14> history;
    struct Contribution{int actor=-1;uint32_t tick=0;};
    std::array<Contribution,Players> assist;
    uint32_t seed=1;
    int order=1,historyCount=0;
    int lastTeam=-1;
};
bool Settle(const Arena& map,Vec raw,Vec& ground);
Refusal SupportTarget(const Arena& map,const Round& game,int slot,Vec& target);
bool CanRelay(const Round& game,int team,const Arena& map);
bool RelayPad(const Arena& map,const Round& game,int team,Vec& spot);
bool Protected(const Arena& map,Vec goal,double radius);
double DeviceRange(Vec eye,Vec unit,Vec base);
const char* Objective(const Round& state,int slot);
}
