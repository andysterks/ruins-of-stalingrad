#pragma once
#include "Combat/Soldier.h"
#include "Combat/Instances.h"

class AWorksSite;
namespace Arsenal
{
struct FCompany
{
    struct FKit
    {
        FSurface Geometry[Volga::PieceCount];
        FInstances Mesh[Volga::PieceCount];
    };
    FKit Kits[2];
    FSoldier Men[Population];
    FPost Layout[Population];
    uint32 Seed=0;
    int32 Fallbacks=0;
    int32 StaticBudget=0;
    void Init(AWorksSite& site,uint32 seed);
    void Scatter(const AWorksSite& site,uint32 seed,FVector avoid);
    void Reset(bool showPair);
    void ShowPair(bool enable);
    void Sync(int32 index);
    void Flush();
    int32 Remaining() const;
    bool Trace(FVector from,FVector dir,FContact& hit) const;
    bool Expose(const FSurface& site,int index,FVector origin,double& distance,double& power,int32& mask,FVector& spot) const;
};
}
