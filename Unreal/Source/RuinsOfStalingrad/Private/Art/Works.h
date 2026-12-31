#pragma once
#include "Art/Form.h"
#include "Art/District.h"
#include <string>

namespace Volga
{
// Coordinates in metres. The rail line runs along Y. The surface of the shop
// is the datum. Every art builder can add much simpler collision independently.
constexpr double WalkZ=4.20;
constexpr double CellarZ=-3.36;
constexpr double CellarX=-18.50;
constexpr double StairY=15.60;
constexpr double HallBack=10.50;
constexpr double RimY=34.0;
constexpr Vec Up{0,0,1};
constexpr Vec North{1,0,0};
constexpr Vec East{0,1,0};
constexpr Color Brick=0x844f42, Burnt=0x663e35, Lintel=0xb1a194, Iron=0x3a4145;
constexpr Color Gold=0xc4964d, Brass=0xa57a41, Teal=0x42656a, Tar=0x21262b;
constexpr Color Metal=0x667376, Paper=0xe5d6b6, Wood=0x885e40, Rust=0x714535;
constexpr Color Floor=0x736e67, StoneGrey=0x8d847c, Dust=0xab937b;

struct Fixture { Vec at; Color color; float power, radius; int support=-1; };
struct Works
{
    Mesh main, glow, solid, sky, distant, people, hoist;
    std::vector<Vec> vents;
    std::vector<Fixture> lights;
    Random rng{4271942};
    int district=WorksBlock;
    // Index ranges preserve which building owns the geometry, including
    // weathering drawn later. They never include the street or the other flat.
    struct Span { size_t main=0,solid=0,glow=0; };
    Span Mark() const {return {main.indices.size(),solid.indices.size(),glow.indices.size()};}
    struct Flat
    {
        std::array<Span,2> shell{},dressing{};
        std::array<Span,2> stairs[2]{};
    };
    std::array<Flat,2> flats{};
    std::array<Span,2> laundry{},pavement{},chips{},rails{},runoff{};
    std::array<Span,2> litter[3]{};
    struct Pendant {std::array<Span,2> geometry;size_t light;};
    std::vector<Pendant> pendants;
    std::vector<std::array<Span,2>> roadside;
    void Loose(Span from){if(collapseSite)roadside.push_back({from,Mark()});}
    void StreetCar();
    struct CarSection {std::array<Span,2> geometry;int id;};
    std::vector<CarSection> carriage;
    bool collapseSite=false;
    double PartitionX(double x,double level) const
    {
        // The trial's two end doors must lead into rooms. In the original
        // flat a partition starts right on the centre line of each doorway.
        if(collapseSite && level<1. && std::abs(x)>12.)
            return x<0.?-14.47:14.47;
        return x;
    }
    void Mass(Vec p, Vec size, Color color, double yaw=0.)
    {
        main.Box(p,size,color,yaw);
        solid.Box(p,size,0,yaw);
    }
    void Wall(Vec a, Vec b, double width, double high, Color color);
    void Rail(Vec a, Vec b, double height, bool barrier=true);
    void Arch(Vec center, Vec normal, double half, double rise, double depth, Color color);
    void Window(Vec center, Vec normal, double width, double height, double rise, bool glass);
    void Broken(Vec a, Vec b, double width, double h0, double h1, Color color);
    void Lamp(Vec top, double drop, float power=430., float radius=5.);
    void Rubble(Vec p,double r,double height, int count=20);
    void Crate(Vec p,double l,double w,double h,double yaw=0.);
    void Drum(Vec p,Color enamel=Rust, double yaw=0.);
    void Spool(Vec p,double yaw=0.,double scale=1.);
    void Machine(Vec p,double yaw,bool drill=false);
    void BuildHall();
    void BuildGantry();
    void BuildWings();
    void BuildYard();
    void BuildScars();
    void ShellPit(Vec center, double half, Color soil);
    void BuildCellar();
    void BuildSky();
    void BuildPeople();
    void Build(int id=WorksBlock);
    void BuildFoundry();
    void BuildHouses();
    void BuildElevator();
    void BuildLanding();
    void BuildStation();
    void Precinct(Color paving, Color edge, bool river=false);
    void Shelter(int team);
    void Stair(Vec from, Vec along, double rise,double run,double width,Color cap=Brass);
    void Truss(Vec a,Vec b,double rise,int count,Color c);
    void Barricade(Vec p,double yaw,double length,Color wood=Wood);
    void Lantern(Vec foot, double yaw,bool lit=true);
    void Tree(Vec foot, double scale);
    void Track(Vec from, Vec to, double gauge=1.52);
    void Carriage(Vec center, double yaw,bool tram);
    void Luggage(Vec p,double yaw,int count);
    void Canopy(Vec foot,Vec along, double size, Color cloth);
    void Cable(Vec from,Vec to,double sag);
};
Mesh Rifle(bool firstPerson=true);
Mesh Bolt();
Mesh Clip();
Mesh Grenade(bool held=false);
Mesh StickGrenade(bool held=true);
Mesh ThrowingHand(int team=1,bool released=false);
struct Entry
{
    const char* name;
    Vec feet;
    double yaw, pitch;
};
inline constexpr Entry Stops[]={
    {"Rail yard",{-14.95,-.90,0},4,7},
    {"Machine hall",{1.74,-5.15,0},129,7},
    {"Gantry walk",{8.7,11.5,WalkZ},-131,-12},
    {"Steam cellar",{CellarX,-9.4,CellarZ},90,-3},
    {"Pump house",{-6.68,27.52,0},2.8,5.5},
    {"Gatehouse",{-7.,-28.,0},-1.,2},
    {"Uniform studies",{-4.46,-10.9,0},0.,-12.}
};
const char* Zone(Vec eye);
}
