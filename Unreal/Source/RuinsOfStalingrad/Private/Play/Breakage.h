#pragma once
#include "Play/Arena.h"
#include "Play/Tram.h"
#include <bitset>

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
// The front rooms, rear rooms and connecting corridor share the same nine
// longitudinal bays. Only the front has a balcony. All rows use the same
// metres as the actual section cuts for damage, cover and player movement.
constexpr int RadiusInBays=4, Bays=2*RadiusInBays+1;
constexpr double Width=4.16, Face=-12.44, Spine=-16.71, Height=3.32;
enum Tier { Lower, Deck, Room, Roof, Balcony, Tiers };
enum Row { Street, Rear, Hall };
inline constexpr std::array<Row,3> Rows{Street,Rear,Hall};
constexpr double Back=-23.069,BackSpine=-19.06;
constexpr double Center(Row row){return row==Street?Face:row==Rear?Back:(BackSpine+Spine)*.5;}
constexpr double Outward(Row row){return row==Rear?-1.:1.;}
constexpr Row RowAt(double y){return y<BackSpine?Rear:y<Spine?Hall:Street;}
constexpr int Amount=(Tiers+8)*Bays;
static_assert(Amount<=255);
constexpr int Piece(House h,int id){return int(h)*Amount+id;}
constexpr int Id(int bay,Tier tier,Row row=Street)
{
    return (int(tier)+(row==Street?0:row==Rear?Tiers:Tiers+4))*Bays+bay+RadiusInBays;
}
constexpr int Bay(int id){return id%Bays-RadiusInBays;}
constexpr Row RowOf(int id){return id<Tiers*Bays?Street:id<(Tiers+4)*Bays?Rear:Hall;}
constexpr Tier Level(int id){return Tier(id/Bays-Id(-RadiusInBays,Lower,RowOf(id))/Bays);}
constexpr bool HasPorch(int n){return n==-2 || n==1;}
constexpr bool InBlock(int n){return n>=-RadiusInBays && n<=RadiusInBays;}
inline int Nearest(double x){return std::clamp(int(std::round(x/Width)),-RadiusInBays,RadiusInBays);}
inline bool Inside(House h,Vec feet){const Vec p=Orient(h,feet);return std::abs(p.x)<=18.74 && p.y>=-23.27 && p.y<=-12.18 && p.z<6.64;}
inline bool OnFront(House h,Vec point){const Vec p=Orient(h,point);return std::abs(p.x)<18.84 && p.y>=Spine && p.y<=-10.57 && p.z>=-.08 && p.z<15.8;}
inline bool OnBuilding(House h,Vec point)
{
    const Vec p=Orient(h,point);
    // The street below a projecting balcony is still street.
    const bool lip=p.z>2.78 && p.z<4.47 && HasPorch(Nearest(p.x)) && p.y<=-10.57;
    return std::abs(p.x)<18.97 && p.y>=-23.41 && (p.y<=-12.02 || lip) && p.z>=-.08 && p.z<15.8;
}
using Mask=std::bitset<Amount>;
struct State
{
    uint32_t seed=1;
    Mask lost=0;
    uint32_t count=0;
    bool Gone(int n,Tier l,Row row=Street) const {return InBlock(n) && (l!=Balcony || row==Street) && lost[Id(n,l,row)];}
};
using Houses=std::array<State,HouseCount>;
Houses Structures(uint32_t seed);
inline bool LineAttached(const Houses& walls)
{
    return !walls[West17].Gone(-3,Room) && !walls[East16].Gone(2,Roof);
}
enum class Source { Dive, Charge, Pass, Mortars, Artillery };
constexpr int Drops=4,Interval=7,Shells=6,MortarInterval=75;
constexpr int HeavyShells=8,HeavyInterval=50;
constexpr int MaxRounds=std::max({Drops,Shells,HeavyShells});
constexpr double MortarRadius=12.,ArtilleryRadius=16.,BatterySpread=20.5;
constexpr bool IsBarrage(Source s){return s==Source::Mortars || s==Source::Artillery;}
constexpr double ScatterRadius(Source s){return s==Source::Artillery?ArtilleryRadius:MortarRadius;}
constexpr double MarkRadius=4.5,ChargeReach=2.4;
constexpr std::array<double,3> ShellPits{.93,1.08,1.23};
constexpr std::array<double,3> HeavyPits{2.02,2.16,2.30};
static_assert(HeavyPits.size()==ShellPits.size());
std::array<Vec,Drops> Pattern(State house,Vec mark);
struct Target
{
    Source source=Source::Dive;
    Vec point{},normal{},order{};
    House side=West17;
    std::array<Vec,MaxRounds-1> tail{};
    Vec dive{};
    // The authority resolves a contact on a cantilever to its bearing.
    // Snapshots carry the resulting damage, never a client-provided part.
    int support=-1;
    int Count() const {return source==Source::Artillery?HeavyShells:source==Source::Mortars?Shells:source==Source::Pass?Drops:1;}
    int Gap() const {return source==Source::Artillery?HeavyInterval:source==Source::Mortars?MortarInterval:Interval;}
    int LastImpact() const {return (Count()-1)*Gap();}
    Vec At(int drop) const {return drop?tail[drop-1]:point;}
};
struct Crater
{
    Vec spot;
    double radius=0.;
    int tick=0;
};
using Craters=std::vector<Crater>;
struct StepChange
{
    int tick;
    State walls,ground;
    bool paving=false;
    Tram::Mask tram=0;
};
struct Failure
{
    State end;
    Mask changed=0;
    // Fixed 50 Hz simulation ticks after impact. A zero means immediate release.
    std::array<int,Amount> detaches{};
    int last=0;
    Target strike;
    Craters cuts;
    Tram::Damage carriage;
    bool Broke() const {return changed.any() || carriage.added;}
    int Release(int id) const {return id<Amount?detaches[id]:carriage.tick[id-Amount];}
    int FinishTick() const {return std::max(last+188,strike.LastImpact()+55);}
    bool New(int n,Tier l,Row row=Street) const {return InBlock(n) && (l!=Balcony || row==Street) && changed[Id(n,l,row)];}
    Mask At(int tick) const;
    int FirstLanding() const {return (IsBarrage(strike.source)?last:strike.LastImpact())+27;}
    int FinalLanding() const {return std::max(strike.LastImpact(),last>=FirstLanding()?last+27:FirstLanding());}
    Mask Landed(int tick) const {return tick<FirstLanding()?Mask{}:tick<FinalLanding()?At(FirstLanding()):changed;}
    std::vector<StepChange> Timeline() const;
    // A collapse is local. A survivor under an intact floor next door stays safe.
    bool Crushes(Vec feet,int tick) const;
};
static_assert(Amount+Tram::Count<=255);
Tram::Damage StrikeCar(Tram::Mask previous,const Target& hit);
Failure Resolve(State old,Target hit,Tram::Mask previous=0);
// A map order uses horizontal metres, independent of the observer. Resolve
// the actual trajectory only after confirmation, keeping spread private.
bool Plot(const Play::Arena& map,const Houses& homes,Source kind,Vec spot,Target& hit);
bool Select(const Play::Arena& map,const Houses& homes,Source kind,Vec eye,Vec aim,Target& hit);
}
