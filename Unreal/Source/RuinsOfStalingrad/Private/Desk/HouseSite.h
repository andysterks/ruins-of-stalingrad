#pragma once
#include "Art/Fracture.h"
#include "Combat/Instances.h"
#include "Play/HouseTrial.h"

class UPointLightComponent;
class UProceduralMeshComponent;
class AWorksSite;
class APlayerController;

namespace Volga::Play::Wire { struct HouseFrame; }

namespace Dispatch
{
class FGame;
struct FHouseLoad;
struct FHouseWorld;

// Per-round presentation and collision. Only the local sandbox and bot
// modes run match rules here. Private rooms receive authoritative frames.
struct FHouseSite
{
    using Surface=UProceduralMeshComponent*;
    AWorksSite* Site=nullptr;
    TSharedPtr<Volga::Breakage::Structure> Shell;
    TSharedPtr<Volga::Works> Block;
    TSharedPtr<FHouseLoad> Pending;
    TSharedPtr<FHouseWorld> Intact;
    UMaterialInterface* Damp=nullptr;
    static constexpr int Sections=Volga::Breakage::Amount*Volga::Breakage::HouseCount;
    Surface Wall[Sections]{},Bulbs[Sections]{},Laundry=nullptr;
    Surface Car[Volga::Tram::Count]{},Scrap=nullptr;
    Volga::Tram::Mask CarMask=0;
    size_t CarHoles=0;
    void SetCar(Volga::Tram::Mask Lost,const Volga::Breakage::Craters& Holes);
    Volga::Breakage::House ViewHouse=Volga::Breakage::West17;
    Surface PavingBase=nullptr,PavingNow=nullptr,WaterBase=nullptr,WaterNow=nullptr;
    UMaterialInterface* Wet=nullptr;
    Surface Piles[Volga::Breakage::HouseCount]{},LastPile=nullptr,EarlyPile=nullptr,DustCloud=nullptr;
    double FirstLanding=0.,FinalLanding=0.;
    UPointLightComponent* Flash=nullptr;
    TArray<TPair<UPointLightComponent*,int>> Lamps;
    TArray<FVector> Cards;
    TArray<FColor> Tints;
    Volga::Breakage::Failure Fall;
    Volga::Play::HouseTrial Trial;
    struct FSlate
    {
        Surface Model;
        int Id;
        FVector Origin,Flight,Spin;
        double Life;
    };
    TArray<FSlate> Chunks;
    struct FMote
    {
        int Type,Index;
        FVector P,V,S;
        double Delay,Life,Turn;
    };
    TArray<FMote> Motes;
    Arsenal::FInstances Plane,Pair,Soviet,Prop,Bomb,Bag,Kit,Bricks,Particles[9];
    Arsenal::FInstances Hands[2],Sleeves;
    bool ShowingHands=false;
    void Init(AWorksSite& SiteActor,Volga::Works& Works,UMaterialInterface* Material);
    void Clear();
    void Start(const Volga::Breakage::Failure& Strike);
    void Show(double Seconds);
    void Sortie(double Seconds);
    void Clouds(double Seconds);
    FVector Craft{},Viewer{};
    FRotator Heading{};
    FVector Shake{};
    int Frame=-36,Take=0,Every=1,Rate=30;
    FString Folder;
    bool Cinematic() const {return Take>0 && Take<10;}
    void Film(FGame& Game,double Dt,FVector& Eye,FRotator& Look);

    void Reset(FGame& Game,uint32 Seed,bool Combat);
    void LoadSounds(FGame& Game);
    void Receive(FGame& Game,const Volga::Play::Wire::HouseFrame& FrameData,const Volga::Play::Round& State);
    void RestoreStreet(const Volga::Breakage::Houses& Homes,const Volga::Breakage::Craters& Holes,Volga::Tram::Mask Lost);
    void ReadControls(FGame& Game,APlayerController& PC,double Dt,bool Enabled=true);
    double SincePacket=0.;
    void Play(FGame& Game,APlayerController& PC,double Dt);
    bool Call(FGame& Game,const Volga::Breakage::Target& Mark);
    void Advance(FGame& Game);
    void Present(FGame& Game);
    void FitCharge(FGame& Game);
    void PlacementView(FGame& Game);
    void Record();
    void Rehearse(FGame& Game);
    void TestField(FGame& Game);
    int Duration() const;
    void FieldCamera(FGame& Game);
#if WITH_EDITOR
    void TrailerSetup(FGame& Game);
    void TrailerCamera(FGame& Game);
#endif
    void Review(FGame& Game);
    void UpdateSounds(FGame& Game,double Dt);
    void PlaceView(FGame& Game);
    void CrossStreet(FGame& Game);
    void CloseChart(FGame& Game);
    void PlotAir(FGame& Game,APlayerController& PC,bool Opening);
    FVector2D Pointer{};
    Volga::Vec Spot{};
    Volga::Breakage::Source MapAircraft=Volga::Breakage::Source::Pass;
    bool ReleaseMouse=false;
    void Exercise(FGame& Game);
    bool AssetsReady=false;
    int Faults=0,TestAmmo=0;
    FString Checks;
    Volga::Breakage::Target Selected;
    int Generation=0,LastBrick=0;
    int Camera=0;
    bool Holding=false,Area=false,Valid=false,Paused=false,External=false,Ordered=false;
    double Clock=0.,Hint=0.,Printed=-12.;
    FString Status;
};
}
