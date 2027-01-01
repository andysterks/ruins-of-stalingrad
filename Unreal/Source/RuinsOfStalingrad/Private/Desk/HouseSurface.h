#pragma once
#include "Play/HouseTrial.h"
#include "Combat/Surface.h"
#include "ProceduralMeshComponent.h"
#include <atomic>

class AWorksSite;
namespace Volga::Breakage { struct Structure; }
namespace Dispatch
{
struct FHouseSite;
struct FStreetSkin;
// Exercised only by the packaged walkthrough and real-client room test.
bool CheckStreetSurface(const FHouseSite& Site);

// Built on a worker. The scene, movement floor and cosmetic raycasts all
// describe one authoritative tick. Only changed visual sections need upload.
struct FHouseWorld
{
    struct FTile
    {
        int32 Index;
        FProcMeshSection Mesh;
    };
    TArray<FTile> Tiles;
    FProcMeshSection NextRoad,NextWater,NextPile[Volga::Breakage::HouseCount];
    Volga::Play::Arena District;
    TSharedPtr<Arsenal::FSurface> Contacts;
    TSharedPtr<const FStreetSkin> Skin;

    static TSharedPtr<const FStreetSkin> Original(const Volga::Works& Works,
        const TSharedPtr<Volga::Breakage::Structure>& Shell);
    bool Build(const TSharedPtr<const FStreetSkin>& Previous,const Volga::Play::StreetFrame& Frame,
        const Volga::Breakage::Houses& PreviousGround,bool Routes,const std::atomic_bool& Cancel);
    void Store(AWorksSite& Site);
    void Apply(AWorksSite& Site);
};
}
