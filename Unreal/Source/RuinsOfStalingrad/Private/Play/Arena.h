#pragma once
#include "Art/Works.h"
#include <memory>

namespace Volga::Play
{
constexpr double Radius=.267, StairRise=.278, FullHeight=1.785, LowHeight=1.213, FlatHeight=.496;
constexpr double HumanEye=1.623, LowEye=1.049, FlatEye=.347;
constexpr double NoFloor=-48.;
struct Impact
{
    double range=192.;
    Vec normal{};
    Color paint=0;
    int support=-1;
};
class SightLines
{
public:
    void Build(const Mesh& model);
    // A private room can reference immutable street geometry across every
    // collision snapshot. Leaves contain a single mesh, never other layers.
    void Include(std::shared_ptr<const SightLines> layer);
    bool Ray(Vec eye,Vec unit,Impact& hit) const;
    bool Clear(Vec a,Vec b,double trim=.02) const
    {
        const auto d=b-a;
        Impact hit{d.Length()-trim};
        return !Ray(a,Unit(d),hit);
    }
    size_t Cost() const;
private:
    struct Point
    {
        float x,y,z;
        Vec Read() const {return {x,y,z};}
        static Point Pack(Vec p){return {float(p.x),float(p.y),float(p.z)};}
        float Component(int i) const {return i==0?x:i==1?y:z;}
    };
    // RGB is 24 bits. Keep the existing 40-byte ray triangle footprint
    // including the one-based section index for detachable trim.
    struct Triangle {Point a,b,c;uint32_t color:24,anchor:8;};
    static_assert(sizeof(Triangle)==40);
    struct Leaf {Point lo,hi;int first,count;};
    std::vector<std::shared_ptr<const SightLines>> layers;
    std::vector<Triangle> faces;
    std::vector<Leaf> nodes;
    int Divide(int left,int right);
    bool Visit(int index, Vec origin,Vec direction,Vec inverse,Impact& hit) const;
};
struct Clearance
{
    double floor=NoFloor,ceiling=128.;
    bool fits(double z,double h) const {return std::max(z,floor)+h<=ceiling+.001;}
};
// Vertical intervals retain separate playable floors at the same XY.
// A cell contains the surfaces swept inside its square, even a thin rail.
class Paving
{
public:
    static constexpr double UnitSize=.125;
    void Build(const Mesh& model,const District& map);
    Clearance Room(Vec p,double step,double radius=Radius) const;
    bool CanStand(Vec& p,double height=FullHeight,double step=StairRise,double radius=Radius) const;
    bool Path(Vec a,Vec b,double height=FullHeight,double radius=Radius) const;
    std::vector<double> Levels(double x,double y) const;
    size_t Cost() const;
private:
    struct Span {int16_t bottom,top;bool operator==(const Span&) const=default;};
    struct Strip
    {
        Span spans[8]{};
        int16_t count=0;
        void Add(double bottom,double top);
        bool operator==(const Strip& other) const
        {
            return count==other.count && std::equal(spans,spans+count,other.spans);
        }
    };
public:
    // Cutting the first crater replaces the flat road slab with a surface.
    // Most changed columns then form long, identical runs. Keep one copy
    // of each run while the remaining bombs and falling floors are queued.
    struct Patch
    {
        struct Run {int first;uint16_t length;int16_t depth;};
        std::vector<Run> runs;
        // A crater usually has one surface. Keep all playable upper floors
        // where present, without reserving eight intervals for every slope.
        std::vector<Span> spans;
        size_t Cost() const {return runs.capacity()*sizeof(Run)+spans.capacity()*sizeof(Span);}
    };
    Patch Difference(const Paving& base) const;
    void Apply(const Paving& base,const Patch& changes);
private:
    std::vector<Strip> grid;
    int width=0,height=0;
    Vec origin;
    void Paint(Vec a,Vec b,Vec c,bool bank);
};
struct Waypoint
{
    Vec p;
    std::array<int,8> next{};
    int count=0;
    int island=-1;
};
struct Travel
{
    bool found=false;
    double cost=0.;
    int visited=0;
    std::vector<Vec> steps;
};
struct Avoid
{
    Vec spot;
    double distance=0.,cost=0.;
};
class Streets
{
public:
    static constexpr double Spacing=.625;
    void Build(const Paving& floor,const District& map);
    int Find(Vec p,double distance=2.9,int island=-1) const;
    Travel Route(const Paving& floor,Vec start,Vec end,std::span<const Avoid> danger={}) const;
    std::vector<Waypoint> nodes;
    int Largest=0;
    size_t Cost() const;
private:
    Vec origin;
    int width=0,height=0;
    std::vector<int> heads,links;
};
struct Arena
{
    int district=0;
    Paving floor;
    Streets walk;
    SightLines scene;
    bool tramStarts=false;
    const District& Info() const {return Block(district,tramStarts);}
    void Build(const Works& w,bool routes=true)
    {
        district=w.district;
        tramStarts=w.collapseSite;
        floor.Build(w.solid,Info());
        if(routes) walk.Build(floor,Info());
        scene.Build(w.main);
    }
    size_t Cost() const {return floor.Cost()+scene.Cost()+walk.Cost();}
};
}
