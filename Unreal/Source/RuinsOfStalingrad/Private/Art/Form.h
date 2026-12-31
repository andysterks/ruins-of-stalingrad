#pragma once

#include "Meters.h"
#include <initializer_list>

namespace Volga
{
using Color = uint32_t;
// Collision-only triangles that enclose solid ground beneath their surface.
constexpr Color FillToGrade=1u<<24;

inline Vec Cross(Vec a, Vec b)
{
    return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}
inline Vec Unit(Vec a)
{
    const double length = a.Length();
    return length > .0000001 ? a * (1. / length) : Vec{0, 0, 1};
}
inline Vec RotateZ(Vec a, double yaw)
{
    return Direction(yaw) * a.x + Direction(yaw).Right() * a.y + Vec{0, 0, a.z};
}

Color Mix(Color a, Color b, double t);
Color Tint(Color a, double scale);
struct Vertex
{
    float x, y, z;
    float nx, ny, nz;
    float u, v;
    Color color;
    Vec Point() const { return {x, y, z}; }
    Vec Normal() const { return {nx, ny, nz}; }
};
// Authored in metres. Store outward normals with right-hand winding,
// then change the index order once when uploading to Unreal.
struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<int> indices;
    // Sparse triangle ranges for geometry attached to another section.
    // Index offsets stay sorted as the district is assembled.
    struct Anchor {size_t begin,end;int part;};
    std::vector<Anchor> anchors;
    void Attach(size_t begin,int part)
    {
        if(begin>=indices.size())return;
        if(!anchors.empty() && anchors.back().part==part && anchors.back().end==begin)
            anchors.back().end=indices.size();
        else anchors.push_back({begin,indices.size(),part});
    }
    int Add(Vec p, Vec normal, Color color, double u, double v);
    int Add(Vec p, Vec normal, Color color);
    void Face(int a, int b, int c) { indices.push_back(a); indices.push_back(b); indices.push_back(c); }
    void Tri(Vec a, Vec b, Vec c, Color color);
    void Quad(Vec a, Vec b, Vec c, Vec d, Color color);
    void Card(Vec a, Vec b, Vec c, Vec d, Color bottom, Color top, Vec normal);
    void Box(Vec center, Vec size, Color color, double yaw = 0.);
    void Beam(Vec a, Vec b, double width, double height, Color color);
    void Tube(Vec a, Vec b, double radius, Color color, int sides = 12, double endRadius = -1., bool caps = true);
    void Ellipsoid(Vec center, Vec radius, Color color, int slices = 10, int stacks = 6, double yaw = 0.);
    // Planar bevels, with the long dimension running along the local X axis.
    void Block(Vec center, Vec size, double cut, Color color, double yaw = 0.);
    void Stone(Vec center, Vec radius, Color color, Random& rng, int sides = 6);
    void Hoop(Vec center, Vec axis, double radius, double thickness, Color color, int sides = 12);
    void Lettering(Vec base, Vec normal, const char* text, double height, Color color);
    void Append(const Mesh& source, Vec location, double yaw = 0., double scale = 1.);
};
}
