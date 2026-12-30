#pragma once
#include "Play/Arena.h"

namespace Volga::Breakage
{
// Work in a common local frame. The two tenements face one another across
// the tram line, so the same half turn takes a world point into or out of it.
enum House : uint8_t { West17, East16, HouseCount };
inline constexpr std::array<House,HouseCount> Both{West17,East16};
constexpr int Number(House h){return h==West17?17:16;}
constexpr House SideOf(Vec p){return p.y>0.?East16:West17;}
constexpr Vec Orient(House h,Vec p){return h==West17?p:Vec{-p.x,-p.y,p.z};}
House DrawHouse(uint32_t seed);
// Each facade has its own mask. Never shift a mask by a render index.
constexpr int RadiusInBays=4, Bays=2*RadiusInBays+1;
constexpr double Width=4.16, Face=-12.44, Spine=-16.71, Height=3.32;
enum Tier { Lower, Deck, Room, Roof, Balcony, Tiers };
constexpr int Amount=Tiers*Bays;
constexpr int Piece(House h,int id){return int(h)*Amount+id;}
constexpr int Id(int bay,Tier tier){return int(tier)*Bays+bay+RadiusInBays;}
constexpr int Bay(int id){return id%Bays-RadiusInBays;}
constexpr Tier Level(int id){return Tier(id/Bays);}
constexpr bool HasPorch(int n){return n==-2 || n==1;}
constexpr bool InBlock(int n){return n>=-RadiusInBays && n<=RadiusInBays;}
inline int Nearest(double x){return std::clamp(int(std::round(x/Width)),-RadiusInBays,RadiusInBays);}
inline bool Inside(House h,Vec feet){const Vec p=Orient(h,feet);return std::abs(p.x)<=18.74 && p.y>=-23.27 && p.y<=-12.18 && p.z<6.64;}
inline bool OnFront(House h,Vec point){const Vec p=Orient(h,point);return std::abs(p.x)<18.84 && p.y>=Spine && p.y<=-10.57 && p.z>=-.08 && p.z<15.8;}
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
using Houses=std::array<State,HouseCount>;
Houses Structures(uint32_t seed);
inline bool LineAttached(const Houses& walls)
{
    return !walls[West17].Gone(-3,Room) && !walls[East16].Gone(2,Roof);
}
enum class Source { Dive, Charge, Pass };
constexpr int Drops=4,Interval=7;
constexpr double MarkRadius=4.5,ChargeReach=2.4;
std::array<Vec,Drops> Pattern(State house,Vec mark);
struct Target
{
    Source source=Source::Dive;
    Vec point{},normal{},order{};
    House side=West17;
    std::array<Vec,Drops-1> tail{};
    int Count() const {return source==Source::Pass?Drops:1;}
    Vec At(int drop) const {return drop?tail[drop-1]:point;}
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
    Target strike;
    bool New(int n,Tier l) const {return InBlock(n)&&(changed&Bit(Id(n,l)))!=0;}
    Mask At(int tick) const;
    std::vector<StepChange> Timeline() const;
    // A collapse is local. A survivor under an intact floor next door stays safe.
    bool Crushes(Vec feet,int tick) const;
};
Failure Resolve(State old,Target hit);
bool Select(const Play::Arena& map,const Houses& homes,Source kind,Vec eye,Vec aim,Target& hit);
}
