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
struct FStreetSkin;

// Per-round presentation and collision. Only the local sandbox and bot
// modes run match rules here. Private rooms receive authoritative frames.
struct FHouseSite;

// One visual and sound track per call. Geometry and collision are merged
// separately, so a second aircraft can never undo a breach or a crater.
struct FStrikeView
{
    using Surface=UProceduralMeshComponent*;
    Surface DustCloud=nullptr;
    UPointLightComponent* Flash=nullptr;
    TArray<FVector> Cards;
    TArray<FColor> Tints;
    Volga::Breakage::Failure Fall;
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
    Arsenal::FInstances Plane,Pair,Soviet,Prop,Bomb,Bag,Bricks,Particles[9];
    FVector Craft{},Shake{};
    FRotator Heading{};
    int Serial=0,Author=0,LastBrick=0;
    bool Ordered=false;
    double Clock=0.,Printed=-12.;
    bool InitView(AWorksSite& Site);
    void ClearView();
    void Start(FHouseSite& Street,const Volga::Breakage::Failure& Strike);
    void Show(double Seconds,FVector Viewer);
    void Sortie(double Seconds);
    void Clouds(double Seconds,FVector Viewer);
    void PlayView(FGame& Game,const Volga::Play::HouseStrike* Shot,double Dt,double SincePacket,FVector Viewer);
};
struct FHouseSite : FStrikeView
{
    using Surface=UProceduralMeshComponent*;
    AWorksSite* Site=nullptr;
    TSharedPtr<Volga::Breakage::Structure> Shell;
    TSharedPtr<const FStreetSkin> BaseSkin,Skin;
    TArray<Surface> GroundTiles;
    int Swaps=0,Deferred=0,MaxSlip=0;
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
    Surface Piles[Volga::Breakage::HouseCount]{};
    Volga::Play::HouseTrial Trial;
    TArray<TSharedPtr<FStrikeView>> ExtraViews;
    int Presented=0;
    void ApplyFacade(const Volga::Breakage::Houses& Homes,Volga::Tram::Mask Lost,const Volga::Breakage::Craters& Holes);
    TArray<TPair<UPointLightComponent*,int>> Lamps;
    Arsenal::FInstances Kit,HandBag;
    Arsenal::FInstances Hands[2],Sleeves;
    bool ShowingHands=false;
    void Init(AWorksSite& SiteActor,Volga::Works& Works,UMaterialInterface* Material);
    void Clear();
    FVector Viewer{};
    int Frame=-36,Take=0,Every=1,Rate=30;
    FString Folder;
    bool Cinematic() const {return Take>0 && Take<10;}
    void Film(FGame& Game,double Dt,FVector& Eye,FRotator& Look);

    void Reset(FGame& Game,uint32 Seed,bool Combat);
    void LoadSounds(FGame& Game);
    void Receive(FGame& Game,const Volga::Play::Wire::HouseFrame& FrameData,const Volga::Play::Round& State);
    void RestoreStreet(const Volga::Breakage::Houses& Homes,const Volga::Breakage::Houses& Ground,const Volga::Breakage::Craters& Holes,Volga::Tram::Mask Lost);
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
    int Generation=0;
    int Camera=0;
    bool Holding=false,Area=false,Valid=false,Paused=false,External=false;
    double Hint=0.;
    FString Status;
};
}
