#pragma once
#include "Play/Breakage.h"

namespace Volga::Breakage
{
struct Fabric
{
    Mesh main,solid,glow;
    void AppendTo(Works& dst) const;
};
struct Shard
{
    int owner=0;
    Vec pivot,extent;
    Mesh skin;
};
struct Structure
{
    std::array<Fabric,Amount> part;
    // Extract parts directly from the district's authored geometry. The
    // caller retains the public street, spine, rear rooms and other buildings.
    void Split(Works& district);
    void Assemble(Works& dst,State damage,const Fabric& rubble) const;
    std::vector<Shard> Fragments(const Failure& hit) const;
};
Fabric Debris(State damage);
Mesh DiveBomber();
Mesh TwinEngine();
Mesh Propeller();
Mesh BombCasing();
Mesh ChargeBag();
}
