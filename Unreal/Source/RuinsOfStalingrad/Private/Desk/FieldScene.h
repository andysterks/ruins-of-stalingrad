#pragma once
#include "Combat/Effects.h"
#include "Play/Observer.h"
#include "RuinsMode.h"
#include "UObject/StrongObjectPtr.h"

namespace Dispatch
{
inline FVector Unreal(Volga::Vec p){return {p.x,p.y,p.z};}
inline Volga::Vec Metres(FVector v){return {v.X,v.Y,v.Z};}

void DressRig(Arsenal::FSoldier& Body,int Index,const Volga::Play::Man& Man);
struct FInventory
{
    struct FWeapon
    {
        UProceduralMeshComponent *Base=nullptr,*Slide=nullptr,*Magazine=nullptr,*Left=nullptr;
    };
    FWeapon Guns[2];
    UProceduralMeshComponent *Frag=nullptr,*Hand=nullptr,*Release=nullptr,*Chart=nullptr;
    void Init(AWorksSite& Site,int Slot);
    void Present(int Slot,const Volga::Play::Man& Player,double Time,double Dt,FVector Eye,FRotator Angle,bool Show);
    bool Stowing=false;
    double Bob=0.,Motion=0.,Run=0.,Tilt=0.,Drift=0.,Previous=0.,Lower=0.,Lift=0.,Load=0.;
};
enum class ECue : int
{
    Rifle1,Rifle2,Rifle3,Pistol,MachinePistol,Drum,LightMG,Pan,
    Launch,Blast,Metal,Strike,Brick,Thud,Ground,Clip,Bolt,Magazine,Pin,
    Case,Phone,Radio,Whistle,UnderFire,Switch,Score,Count,
    // Loaded for both online and offline Twin Houses.
    Siren=Count,Engines,Rupture,Masonry,Cracking,Artillery,ShellWind,HouseCount
};
struct FIncident
{
    FString Who,Whom,How;
    double Left=0.;
    int Side=0,Victim=0;
    bool Head=false;
};
struct FFeedback
{
    FIncident Feed[4];
    FString Tags[Volga::Play::Players];
    FString Person(int Index,int Local) const;
    FString Signal,Detail,Notice,Downed,Extra;
    double Alert=0.,Banner=0.,Hit=0.,Flinch=0.,Red=0.,Pressure=0.,HurtAngle=0.;
    int Marker=-1;
    bool Fatal=false;
    void Brief(const FString& Head,const FString& Sub=FString(),double Duration=2.6);
    void Hint(const FString& Msg,double Time=1.89);
    void Decay(double Dt);
    void Log(const Volga::Play::Event& Event,const Volga::Play::Round& State,int Slot);
};
class FFieldScene
{
public:
    int Slot=0;
    ARuinsWalker* Owner=nullptr;
    AWorksSite* Site=nullptr;
    Arsenal::FCompany Soldiers;
    Arsenal::FEffects Fx;
    FInventory Hands;
    TStrongObjectPtr<UTexture2D> Plan;
    void Chart();
    FFeedback News;
    FVector Eye=FVector::ZeroVector;
    FRotator Angle=FRotator::ZeroRotator;
    float FieldOfView=92.f;
    double MotionScale=1.,Time=0.,InCloud=0.,Whitening=0.,Danger=0.;
    int Blasts=0,Bullets=0,Impacts=0,Drops=0,Severed=0,Steps=0,Received=0,Settled=0;
#if WITH_EDITOR
    // Optional offline camera rail for the editor's replay recorder.
    FVector RailEye{};
    FRotator RailAngle{};
    float RailFOV=0.f;
#endif
    void Init(ARuinsWalker& Walker,int Player);
    void Update(const Volga::Play::Observer& State,const Volga::Play::Events& Events,double Dt,bool SeeHands);
    void Immediate(int Gun);
    void Sound(ECue Cue,float Volume,float Pitch=1.f,const FVector* Where=nullptr);
private:
    Arsenal::FInstances Guns[Volga::Play::Frag],Satchel,Station[2],Bombs[2],Held[2],Smoke[2];
    int Lives[6]{},Equipment[6]{},Shoe[6]{},Call[2]{};
    double Footing[6]{},ShotAt[6]{},Charge[6]{},Fall[6]{};
    bool Ready[6]{},Toss[6]{},Cycle[6]{};
    double Floor=0.,Shake=0.,Remainder=0.,DropTime=0.,LastBang=-5.,Vertical=0.,NowAimed=0.;
    bool Fallen=false,Planted=false;
    FVector FallEye=FVector::ZeroVector;
    FQuat FallAngle=FQuat::Identity;
    Volga::Random Random{1492};
    void Equip();
    void Move(const Volga::Play::Round& State,double Dt);
    void Uniform(int Index,const Volga::Play::Man& Player);
    void Action(const Volga::Play::Event& Event,const Volga::Play::Round& State);
    void World(const Volga::Play::Round& State,double Dt);
    void Camera(const Volga::Play::Round& State,double Dt);
    void Display(const Volga::Play::Round& State,double Dt,bool SeeHands);
    void Report(int Gun,const FVector* At);
};
}
