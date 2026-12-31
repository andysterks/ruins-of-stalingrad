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
    Fabric line,road,grit,track;
    std::vector<Fabric> props;
    Mesh pools;
    Mesh Water(std::span<const Crater> holes) const;
    Fabric Pavement(std::span<const Crater> holes) const;
    // Extract parts directly from the district's authored geometry. The
    // exterior stair flights belong to the parts that carry their landings.
    void Split(Works& district);
    void Assemble(Works& dst,const Houses& walls,const Houses& ground,
        std::span<const Crater> holes={},Mesh* surface=nullptr) const;
    std::vector<Shard> Fragments(const Failure& hit) const;
};
Fabric Debris(House h,State damage);
void FallenMasonry(Fabric& out,House h,const State& damage);
Mesh DiveBomber();
constexpr double RackPosition(int i){return (i-(Drops-1)*.5)*1.55;}
Mesh TwinEngine(bool soviet=false);
Mesh Propeller();
Mesh BombCasing();
Mesh ChargeBag();
Mesh PlantingHand(bool left);
Mesh PlantingSleeve();
}
