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
    std::array<Fabric,Amount*HouseCount> part;
    Fabric line;
    // Extract parts directly from the district's authored geometry. The
    // caller retains the public street, spine, rear rooms and other buildings.
    void Split(Works& district);
    void Assemble(Works& dst,const Houses& walls,const Houses& ground) const;
    std::vector<Shard> Fragments(const Failure& hit) const;
};
Fabric Debris(House h,State damage);
Mesh DiveBomber();
constexpr double RackPosition(int i){return (i-(Drops-1)*.5)*1.55;}
Mesh TwinEngine();
Mesh Propeller();
Mesh BombCasing();
Mesh ChargeBag();
Mesh PlantingHand(bool left);
Mesh PlantingSleeve();
}
