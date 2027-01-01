#pragma once
#include "Play/Breakage.h"

namespace Volga::Breakage
{
struct Fabric
{
    Mesh main,solid,glow;
    void AppendTo(Works& dst) const;
};
// The desktop draws the street in one piece. The room server uses
// the same two-metre cells in smaller rectangles so a new crater can
// share unchanged collision surfaces with all earlier impacts.
struct RoadTile
{
    int left,bottom,right,top;
    static RoadTile Entire();
    bool Affected(const Crater& hole) const;
    Fabric Form(std::span<const Crater> holes) const;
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
    std::array<Fabric,Tram::Count> wagon;
    Fabric line,road,grit,track;
    std::vector<Fabric> props;
    Mesh pools;
    Mesh Water(std::span<const Crater> holes) const;
    Fabric Pavement(std::span<const Crater> holes) const;
    void DressRoad(Fabric& terrain,std::span<const Crater> holes) const;
    // Extract parts directly from the district's authored geometry. The
    // exterior stair flights belong to the parts that carry their landings.
    void Split(Works& district);
    // Both the desktop and server enumerate exactly the same retained
    // sections. Only the latter needs to share their ray trees across rooms.
    template<class Visit> void Standing(const Houses& walls,Tram::Mask tram,Visit visit) const
    {
        if(LineAttached(walls))visit(line);
        for(int i=0;i<Tram::Count;++i)if(!Tram::Gone(tram,i))visit(wagon[i]);
        for(auto h:Both)for(int id=0;id<Amount;++id)
            if(!walls[h].lost[id])visit(part[Piece(h,id)]);
    }
    void Assemble(Works& dst,const Houses& walls,const Houses& ground,
        std::span<const Crater> holes={},Mesh* surface=nullptr,Tram::Mask tram=0) const;
    std::vector<Shard> Fragments(const Failure& hit) const;
};
double Grade(Vec p,std::span<const Crater> holes);
Fabric Wreck(Tram::Mask tram,std::span<const Crater> holes);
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
