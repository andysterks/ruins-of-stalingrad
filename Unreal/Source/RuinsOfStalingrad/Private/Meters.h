#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

// Everything in the simulation uses metres, seconds and radians. X is forward,
// Y is right. Presenters convert to engine units at the rendering boundary.
namespace Volga
{
constexpr double Pi = 3.141592653589793;
constexpr double Deg = Pi / 180.;
constexpr double Step = 1. / 100.;
constexpr double Square(double x) { return x * x; }
inline double Clamp(double x, double a = 0., double b = 1.) { return std::clamp(x, a, b); }
inline double Smooth(double a, double b, double x)
{
    const double t = Clamp((x - a) / (b - a));
    return t * t * (3. - 2. * t);
}
inline double Wrap(double a) { return std::remainder(a, 2. * Pi); }
inline double Approach(double a, double b, double change) { return a + Clamp(b - a, -change, change); }

struct Vec
{
    double x = 0, y = 0, z = 0;
    Vec operator+(Vec p) const { return {x + p.x, y + p.y, z + p.z}; }
    Vec operator-(Vec p) const { return {x - p.x, y - p.y, z - p.z}; }
    Vec operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec operator-() const { return {-x,-y,-z}; }
    Vec& operator+=(Vec p) { x+=p.x;y+=p.y;z+=p.z;return *this; }
    Vec& operator-=(Vec p) { x-=p.x;y-=p.y;z-=p.z;return *this; }
    double Sq() const {return Dot(*this);}
    Vec Flat() const {return {x,y,0.};}
    double Heading() const {return std::atan2(y,x);}
    double Elevation() const {return std::atan2(z,std::sqrt(FlatSq()));}
    double Dot(Vec p) const { return x * p.x + y * p.y + z * p.z; }
    double FlatSq() const { return Square(x) + Square(y); }
    double Length() const { return std::sqrt(Dot(*this)); }
    Vec Right() const { return {-y, x, 0}; }
};
inline Vec operator*(double s,Vec p) { return p*s; }
inline Vec Direction(double yaw, double pitch = 0)
{
    return {std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)};
}

struct Random
{
    uint32_t seed;
    double Unit()
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return seed * (1. / 4294967296.);
    }
    double Range(double low, double high) { return low + (high - low) * Unit(); }
};
}
