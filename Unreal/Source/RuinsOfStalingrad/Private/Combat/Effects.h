#pragma once
#include "Combat/Company.h"

class UPointLightComponent;
namespace Arsenal
{
enum class EDebris : uint8
{
    Spray, Blood, Chip, Spark, Pit, Ash, Smoke, Fire, Haze, Flash, Casing, Count
};
struct FFragment
{
    FVector Position=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    FQuat Axis=FQuat::Identity;
    FVector Size=FVector::OneVector;
    double Duration=0.,Age=0.,Spin=0.;
    int32 Owner=-1,Part=-1;
    bool Active=false,Stamped=false;
};
struct FEffectBatch
{
    FInstances Stream;
    TArray<FFragment> Pool;
    int32 Cursor=0;
    int32 Spawned=0;
};
class FEffects
{
    FEffectBatch Batches[int(EDebris::Count)];
    // Collapses and late joins replace the current collision mesh.
    // Keep only its site, which owns the effects for this district.
    const AWorksSite* Terrain=nullptr;
    UPointLightComponent* Flare=nullptr;
    Volga::Random Rng{73142};
    double LightTime=0.,LightDuration=1.;
    float Brightness=0.f;
    FVector Ball();
    FFragment& Emit(EDebris type,FVector p,FVector v,FVector size,double duration);
    void Stamp(EDebris type,FVector p,FVector n,double size);
    void Pulse(FVector at,float intensity,float radius,double time);
    void Animate(EDebris type,FEffectBatch& batch,double dt,const FCompany& company);
public:
    void Init(AWorksSite& site);
    void Reset();
    void ClearUniform(int index);
    void Advance(double dt,const FCompany& company);
    void Spatter(const FSoldier& target,int32 index,int32 part,FVector p,FVector dir,FVector normal,double intensity);
    void SurfaceStrike(FVector point,FVector normal,bool metal);
    void Burst(FVector p);
    void Muzzle(FVector p,FVector d);
    void Eject(FVector p,FVector velocity);
    int32 Count(EDebris type) const {return Batches[int(type)].Spawned;}
};
}
