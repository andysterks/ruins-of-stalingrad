#include "Art/Form.h"

namespace Volga
{
static Color RGB(double r, double g, double b)
{
    const auto byte = [](double a) { return static_cast<uint32_t>(Clamp(a + .5, 0., 255.)); };
    return (byte(r) << 16) | (byte(g) << 8) | byte(b);
}

Color Mix(Color a, Color b, double t)
{
    t = Clamp(t);
    return RGB((a >> 16)*(1.-t) + (b >> 16)*t, ((a >> 8) & 255)*(1.-t) + ((b >> 8) & 255)*t,
        (a & 255)*(1.-t) + (b & 255)*t);
}
Color Tint(Color a, double scale)
{
    return RGB((a >> 16)*scale, ((a >> 8) & 255)*scale, (a & 255)*scale);
}

int Mesh::Add(Vec p, Vec n, Color color, double u, double v)
{
    vertices.push_back({float(p.x), float(p.y), float(p.z), float(n.x), float(n.y), float(n.z), float(u), float(v), color});
    return static_cast<int>(vertices.size()) - 1;
}

int Mesh::Add(Vec p, Vec n, Color color)
{
    if (std::abs(n.z) > .57) return Add(p, n, color, p.x, p.y);
    return Add(p, n, color, std::abs(n.y) > .7 ? p.x : p.y, -p.z);
}

void Mesh::Tri(Vec a, Vec b, Vec c, Color color)
{
    const Vec n = Unit(Cross(b - a, c - a));
    const int i = Add(a, n, color);
    Add(b, n, color);
    Add(c, n, color);
    Face(i, i + 1, i + 2);
}
void Mesh::Quad(Vec a, Vec b, Vec c, Vec d, Color color)
{
    const Vec n = Unit(Cross(c - a, d - b));
    const int i = Add(a, n, color);
    Add(b, n, color);
    Add(c, n, color);
    Add(d, n, color);
    Face(i, i + 1, i + 2);
    Face(i, i + 2, i + 3);
}

void Mesh::Card(Vec a, Vec b, Vec c, Vec d, Color bottom, Color top, Vec normal)
{
    const Vec n = Unit(normal);
    const int i = Add(a, n, bottom, 0, 1);
    Add(b, n, bottom, 1, 1);
    Add(c, n, top, 1, 0);
    Add(d, n, top, 0, 0);
    Face(i, i + 1, i + 2);
    Face(i, i + 2, i + 3);
}

static void Prism(Mesh& mesh, Vec c, Vec x, Vec y, Vec z, Color color)
{
    mesh.Quad(c-x-y+z, c+x-y+z, c+x+y+z, c-x+y+z, Tint(color, 1.035));
    mesh.Quad(c-x+y-z, c+x+y-z, c+x-y-z, c-x-y-z, Tint(color, .84));
    mesh.Quad(c+x-y-z, c+x+y-z, c+x+y+z, c+x-y+z, color);
    mesh.Quad(c-x+y-z, c-x-y-z, c-x-y+z, c-x+y+z, color);
    mesh.Quad(c-x-y-z, c+x-y-z, c+x-y+z, c-x-y+z, color);
    mesh.Quad(c+x+y-z, c-x+y-z, c-x+y+z, c+x+y+z, color);
}
void Mesh::Box(Vec center, Vec size, Color color, double yaw)
{
    const Vec d = Direction(yaw);
    Prism(*this, center, d * (.5 * size.x), d.Right() * (.5 * size.y), {0., 0., size.z * .5}, color);
}
void Mesh::Beam(Vec a, Vec b, double width, double height, Color color)
{
    const Vec f = Unit(b - a);
    const Vec side = std::abs(f.z) < .999 ? Unit(f.Right()) : Vec{0, 1, 0};
    Prism(*this, (a + b) * .5, (b - a) * .5, side * (.5 * width), Cross(f, side) * (.5 * height), color);
}

void Mesh::Tube(Vec a, Vec b, double radius, Color color, int sides, double endRadius, bool caps)
{
    const Vec axis = Unit(b - a);
    const Vec u = std::abs(axis.z) < .999 ? Unit(axis.Right()) : Vec{1, 0, 0};
    const Vec v = Cross(axis, u);
    if (endRadius < 0.) endRadius = radius;
    const auto edge = [&](int i) {
        const double t = i * 2. * Pi / sides;
        return u * std::cos(t) + v * std::sin(t);
    };
    for (int i = 0; i < sides; ++i)
    {
        const Vec p=edge(i), q=edge(i+1);
        if (endRadius == 0.) Tri(a+p*radius,a+q*radius,b,color);
        else Quad(a+p*radius,a+q*radius,b+q*endRadius,b+p*endRadius,color);
        if (caps)
        {
            Tri(a,a+q*radius,a+p*radius,color);
            if (endRadius>0.) Tri(b,b+p*endRadius,b+q*endRadius,color);
        }
    }
}

void Mesh::Ellipsoid(Vec center, Vec radius, Color color, int slices, int stacks, double yaw)
{
    const auto point=[&](int i,int j)
    {
        const Vec p=Direction(2.*Pi*i/slices,(double(j)/stacks-.5)*Pi);
        return center+RotateZ({p.x*radius.x,p.y*radius.y,p.z*radius.z},yaw);
    };
    for(int j=0;j<stacks;++j)
        for(int i=0;i<slices;++i)
        {
            if(j==0) Tri(point(i,j),point(i+1,j+1),point(i,j+1),color);
            else if(j==stacks-1) Tri(point(i,j),point(i+1,j),point(i,j+1),color);
            else Quad(point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1),color);
        }
}

void Mesh::Append(const Mesh& source, Vec location, double yaw, double scale)
{
    const int first = static_cast<int>(vertices.size());
    for (const Vertex& v : source.vertices)
        Add(location + RotateZ(v.Point(),yaw)*scale, RotateZ(v.Normal(),yaw), v.color, v.u, v.v);
    const size_t base=indices.size();
    for(const auto& anchor:source.anchors)
        anchors.push_back({base+anchor.begin,base+anchor.end,anchor.part});
    for (int i : source.indices) indices.push_back(i + first);
}
}
