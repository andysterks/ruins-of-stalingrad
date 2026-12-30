#pragma once

#include "Art/Form.h"

namespace Volga
{
// A downward projection along the wind, shared by the outdoor sound mix and
// the endpoints of the drops. A missing roof panel always lets rain through.
class Catchment
{
public:
    void Project(const Mesh& scene);
    double Exposure(Vec position) const;
    Mesh MakeDrizzle() const;
private:
    static constexpr int Width=500, Depth=490;
    static constexpr Vec Wind{.035,.084,0.};
    static constexpr double Cell=.20;
    std::vector<float> surface;
    static Vec Grid(Vec p);
    double Height(int x,int y) const;
};
Mesh MakeRunoff(Mesh& surroundings,int district=0);
}
