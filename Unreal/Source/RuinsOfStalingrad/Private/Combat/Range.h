#pragma once

#include "Combat/Company.h"
#include "Combat/Kit.h"
#include "Combat/Effects.h"

class ARuinsWalker;
class UProceduralMeshComponent;
class USoundBase;
class USoundAttenuation;
struct FSiteReview;
namespace Arsenal
{
struct FThrow
{
    FVector P=FVector::ZeroVector,V=FVector::ZeroVector;
    double Fuse=0.,Age=0.;
    int Bounces=0;
    bool Rest=false;
};
enum ESample { ReportA,ReportB,ReportC,Blast,Cycle,Feed,Pin,Knock,Strike,Fall,BrickHit,IronHit,SoundCount };

// Only the local playtest owns a range. Actors do not tick for each hit
// volume or cosmetic part. All decisions flow through this one simulation.
class FRange
{
public:
    void Init(ARuinsWalker& player,uint32 seed);
    void Reset(bool shuffle);
    void Update(double dt);
    void ShowPair(bool show);
    void Input(APlayerController& pc,bool running);
    void Cancel();
    void View(double dt);
    void StartThrow(bool shortThrow);
    void Throw();
    void DrawArc();
    bool Shoot();
    void BlastAt(FVector point);
    void Impact(FVector p,FVector dir,const FContact& hit);
    FContact FirstContact(FVector p,FVector dir,double distance) const;
    FKitState Kit;
    FEffects Fx;
    FCompany Company;
    FThrow Bombs[5];
    TArray<FVector> Arc;
    FVector Sight=FVector::ZeroVector;
    int Fired=0,Thrown=0,Exploded=0,Down=0,Bounced=0;
    double Toast=0.,ReportTime=0.,Shake=0.;
    FString Notice,Result;
    void Message(const FString& message,double duration=1.7);
private:
    friend struct ::FSiteReview;
    ARuinsWalker* Player=nullptr;
    AWorksSite* Site=nullptr;
    double Remainder=0.;
    FInstances Grenades;
    UProceduralMeshComponent *Slider=nullptr,*Strip=nullptr,*Held=nullptr,*Arm=nullptr,*ThirdBomb=nullptr;
    void Weapon(double dt);
    void Gear();
    FThrow Aim(bool shortThrow) const;
    void Flight(FThrow& g,double dt,bool preview);
    void AdvanceBombs(int steps);
    void Sound(ESample sample,float volume,float pitch=1.f,const FVector* at=nullptr);
    void Eject();
    void Wet(int index,int part,FVector p,FVector dir,FVector n,double intensity);
    bool Trigger=false,Released=false,Next=false,TopOff=false,Short=false,CancelHold=false;
};
}
