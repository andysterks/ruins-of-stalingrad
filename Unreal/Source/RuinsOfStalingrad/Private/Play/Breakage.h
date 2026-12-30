#pragma once
#include "Play/Arena.h"

namespace Volga::Breakage
{
// The first experiment concerns the street rooms of the west tenement only.
// Bay numbers increase northwards. The cross corridor and back stairs remain.
constexpr int RadiusInBays=4, Bays=2*RadiusInBays+1;
constexpr double Width=4.16, Face=-12.44, Spine=-16.71, Height=3.32;
enum Tier { Lower, Deck, Room, Roof, Balcony, Tiers };
constexpr int Amount=Tiers*Bays;
constexpr int Id(int bay,Tier tier){return int(tier)*Bays+bay+RadiusInBays;}
constexpr int Bay(int id){return id%Bays-RadiusInBays;}
constexpr Tier Level(int id){return Tier(id/Bays);}
constexpr bool HasPorch(int n){return n==-2 || n==1;}
constexpr bool InBlock(int n){return n>=-RadiusInBays && n<=RadiusInBays;}
inline int Nearest(double x){return std::clamp(int(std::round(x/Width)),-RadiusInBays,RadiusInBays);}
inline bool Inside(Vec p){return std::abs(p.x)<=18.74 && p.y>=-23.27 && p.y<=-12.18 && p.z<6.64;}
inline bool OnFront(Vec p){return std::abs(p.x)<18.84 && p.y>=Spine && p.y<=-10.57 && p.z>=-.08 && p.z<15.8;}
using Mask=uint64_t;
constexpr Mask Bit(int id){return Mask{1}<<id;}
static_assert(Amount<=64);
struct State
{
    uint32_t seed=1;
    Mask lost=0;
    uint32_t count=0;
    bool Gone(int n,Tier l) const {return InBlock(n) && (lost&Bit(Id(n,l)))!=0;}
};
enum class Source { Dive, Charge, Pair };
constexpr int Interval=9;
constexpr double MarkRadius=4.5;
std::array<Vec,2> Pattern(State house,Vec mark);
struct Target
{
    Source source=Source::Dive;
    Vec point,normal,second{},order{};
};
struct StepChange
{
    int tick;
    State walls,ground;
};
struct Failure
{
    State end;
    Mask changed=0;
    // Fixed 50 Hz simulation ticks after impact. A zero means immediate release.
    std::array<int,Amount> detaches{};
    int last=0;
    Vec hit,second;
    Source source=Source::Dive;
    bool New(int n,Tier l) const {return InBlock(n)&&(changed&Bit(Id(n,l)))!=0;}
    Mask At(int tick) const;
    std::vector<StepChange> Timeline() const;
    // A collapse is local. A survivor under an intact floor next door stays safe.
    bool Crushes(Vec feet,int tick) const;
};
Failure Resolve(State old,Target hit);
bool Select(const Play::Arena& map,const State& house,Source kind,Vec eye,Vec aim,Target& hit);
}
