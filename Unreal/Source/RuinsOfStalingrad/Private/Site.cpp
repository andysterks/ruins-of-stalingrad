#include "RuinsMode.h"
#include "Desk/HouseSite.h"
#include "Play/Arena.h"
#include "Tasks/Task.h"
#include "Art/Works.h"
#include "Art/Rain.h"
#include "Combat/Surface.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include <map>

namespace
{
using namespace Volga;
FVector Axis(Vec v) { return {v.x,v.y,v.z}; }
FLinearColor Rgb(Color c) { return FLinearColor::FromSRGBColor(FColor(uint8(c>>16),uint8(c>>8),uint8(c))); }

UProceduralMeshComponent* Upload(AActor& owner, const Mesh& mesh, UMaterialInterface* mat, bool shadow,
    bool collision=false, bool movable=false)
{
    if (mesh.indices.empty()) return nullptr;
    auto* component=NewObject<UProceduralMeshComponent>(&owner);
    component->SetMobility(movable?EComponentMobility::Movable:EComponentMobility::Static);
    component->SetCanEverAffectNavigation(false);
    component->SetCastShadow(shadow);
    component->bUseAsyncCooking=false;
    component->bUseComplexAsSimpleCollision=true;
    component->SetGenerateOverlapEvents(false);
    component->SetCollisionProfileName(collision?TEXT("BlockAll"):TEXT("NoCollision"));
    component->SetCollisionEnabled(collision?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    if(collision) component->SetHiddenInGame(true);
    else component->SetMaterial(0,mat);
    component->RegisterComponent();
    TArray<FVector> points, normals;
    TArray<FVector2D> uv,profile;
    TArray<FColor> colors;
    TArray<FProcMeshTangent> tangents;
    TArray<int32> triangles;
    const int32 count=int32(mesh.vertices.size());
    points.Reserve(count);
    if(!collision)
    {
        normals.Reserve(count);colors.Reserve(count);tangents.Reserve(count);
        uv.Reserve(count);profile.Reserve(count);
    }
    for(const auto& v:mesh.vertices)
    {
        points.Add(Axis(v.Point())*100.);
        if(!collision)
        {
            const FVector n=Axis(v.Normal());
            uv.Emplace(v.u,v.v);
            profile.Emplace(v.z,v.nz);
            normals.Add(n);
            colors.Add(Rgb(v.color).ToFColor(false));
            const FVector t=FVector::CrossProduct(n,FMath::Abs(n.Z)<.99?FVector::UpVector:FVector::RightVector).GetSafeNormal();
            tangents.Emplace(t,false);
        }
    }
    triangles.Reserve(int32(mesh.indices.size()));
    for(size_t i=0;i<mesh.indices.size();i+=3)
    {
        triangles.Add(mesh.indices[i]);triangles.Add(mesh.indices[i+2]);triangles.Add(mesh.indices[i+1]);
    }
    component->CreateMeshSection(0,points,triangles,normals,uv,profile,{},{},colors,tangents,collision);
    return component;
}

// Give the renderer useful culling bounds. A cell is one batch, independent
// of the number of bricks, tools, bolts or planks that share its material.
int UploadCells(AActor& owner,const Mesh& src,UMaterialInterface* material)
{
    std::map<std::pair<int,int>,Mesh> cells;
    for(size_t i=0;i<src.indices.size();i+=3)
    {
        const Vertex& a=src.vertices[src.indices[i]];
        const Vertex& b=src.vertices[src.indices[i+1]];
        const Vertex& c=src.vertices[src.indices[i+2]];
        const Vec p=(a.Point()+b.Point()+c.Point())*(1./3.);
        auto& cell=cells[{int(std::floor((p.x+4.)/12.)),int(std::floor((p.y+6.)/12.))}];
        const int n=static_cast<int>(cell.vertices.size());
        cell.vertices.push_back(a);cell.vertices.push_back(b);cell.vertices.push_back(c);
        cell.Face(n,n+1,n+2);
    }
    for (const auto& pair:cells) Upload(owner,pair.second,material,true);
    return int(cells.size());
}
}

// Vary the shapes once, before upload. Nearby curls drift together in the wind,
// so each stack reads as a continuous plume even as the tip disperses.
struct FWorksWeather
{
    Volga::Catchment Rain;
    struct FPuff
    {
        FVector Source;
        double Seed, Size, Period, Offset;
        int32 Start,End;
    };
    TArray<FPuff> Billows;
    TArray<FVector> Local,World;
    TArray<FColor> Colors;
    double Age=0.,Last=-1.;

    Volga::Mesh Init(const std::vector<Volga::Vec>& vents)
    {
        using namespace Volga;
        Mesh stream;
        Random wind{784232};
        for(auto vent:vents)
        {
            const double period=wind.Range(22.,30.);
            for(int j=0;j<24;j++)
            {
                const int32 start=int32(stream.vertices.size());
                const double seed=wind.Range(0.,2.*Pi);
                stream.Ellipsoid({}, {1.,1.,1.},0x666574,6,4,seed);
                for(int32 k=start;k<int32(stream.vertices.size());++k)
                {
                    const Vec point=stream.vertices[k].Point();
                    const double stretch=1.+.19*std::sin(3.4*point.x+2.4*point.y+seed)
                        +.107*std::cos(4.7*point.y+point.z-seed);
                    Local.Emplace((point.x+.19*point.z)*stretch,(point.y*1.31+.46*point.z)*stretch,
                        point.z*(1.+.13*std::cos(seed+point.x*3.)));
                }
                Billows.Add({Axis(vent)*100.,seed,wind.Range(.72,1.24),period,
                    (j+wind.Range(0.,.24))/24.,start,int32(stream.vertices.size())});
            }
        }
        World.SetNumUninitialized(Local.Num());
        Colors.SetNumUninitialized(Local.Num());
        Advance();
        for(int32 i=0;i<World.Num();++i)
        {
            auto& v=stream.vertices[i];
            v.x=float(World[i].X*.01);v.y=float(World[i].Y*.01);v.z=float(World[i].Z*.01);
        }
        return stream;
    }
    void Advance()
    {
        using namespace Volga;
        Last=Age;
        for(const auto& plume:Billows)
        {
            const double t=std::fmod(Age/plume.Period+plume.Offset,1.);
            const double q=plume.Seed;
            const double s=std::sqrt(t);
            const double rad=(119.+243.*s)*plume.Size*Smooth(0.,.032,t)*(1.-Smooth(.71,1.,t));
            const double eddy=Age*.43-15.*t;
            const FVector start=plume.Source+FVector(
                1230.*t*t+(std::cos(q)*129.+183.*std::sin(eddy))*s,
                3110.*t*t+314.*t+(std::sin(q)*130.+110.*std::cos(eddy*.74))*s,
                25.+2250.*t-689.*t*t+(std::sin(q*3.)*133.+142.*std::cos(eddy))*t);
            const FColor c=Rgb(Tint(Mix(0x25272c,0xb6b9b8,t*t),.94+.128*std::cos(q))).ToFColor(false);
            for(int32 i=plume.Start;i<plume.End;++i)
            {
                World[i]=start+Local[i]*rad;
                Colors[i]=c;
            }
        }
    }
};
void AWorksSite::Tick(float dt)
{
    Super::Tick(dt);
    if(!Weather) return;
    Weather->Age+=dt;
    const double time=Weather->Age;
    if(Hook)
    {
        const FVector pivot(-275.,0.,574.);
        const FQuat orientation=FRotator(.39*std::sin(time*1.36),0.,1.62*std::sin(time*1.62)).Quaternion();
        Hook->SetWorldLocationAndRotation(pivot-orientation.RotateVector(pivot),orientation);
    }
    if(Smoke && time-Weather->Last>=1./18.)
    {
        Weather->Advance();
        Smoke->UpdateMeshSection(0,Weather->World,{},{},Weather->Colors,{});
    }
}

ARuinsMode::ARuinsMode()
{
    DefaultPawnClass=ARuinsWalker::StaticClass();
    HUDClass=ARuinsOverlay::StaticClass();
}

void ARuinsMode::StartPlay()
{
    AWorksSite* site=GetWorld()->SpawnActor<AWorksSite>();
    if(site && FParse::Param(FCommandLine::Get(),TEXT("HouseLab")))
    {
        site->House=MakeShared<Dispatch::FHouseSite>();
        site->ConstructSite(Volga::Tenements,true);
    }
    else if(site)
    {
        // Only the automated walkthrough starts in the old range.
        const auto* args=FCommandLine::Get();
        const bool review=FApp::IsUnattended() && (FParse::Param(args,TEXT("WorksWalk")) ||
            FParse::Param(args,TEXT("WorksFilm")) || FParse::Param(args,TEXT("WorksViews")) ||
            FParse::Param(args,TEXT("WorksReview")));
        site->ConstructSite(review?Volga::WorksBlock:Volga::Tenements);
    }
    Super::StartPlay();
}

AWorksSite::AWorksSite()
{
    auto* anchor=CreateDefaultSubobject<USceneComponent>(TEXT("Works"));
    anchor->SetMobility(EComponentMobility::Static);
    SetRootComponent(anchor);
    PrimaryActorTick.bCanEverTick=true;
}
void AWorksSite::ShowFigures(bool show)
{
    if(Figures) Figures->SetHiddenInGame(!show);
}
double AWorksSite::ExposureAt(FVector point) const
{
    if(!Weather) return 0.;
    return Weather->Rain.Exposure({point.X*.01,point.Y*.01,point.Z*.01});
}
UProceduralMeshComponent* AWorksSite::MakeSection(const Volga::Mesh& geometry,UMaterialInterface* surface,bool shadows)
{
    return Upload(*this,geometry,surface,shadows,false,true);
}
UProceduralMeshComponent* AWorksSite::MakeRifle(AActor& owner)
{
    auto* prop=Upload(owner,Volga::Rifle(),Paint,false,false,true);
    if(prop) prop->SetOnlyOwnerSee(true);
    return prop;
}
UProceduralMeshComponent* AWorksSite::MakePiece(AActor& owner,const Volga::Mesh& part)
{
    auto* prop=Upload(owner,part,Paint,true,false,true);
    prop->SetOnlyOwnerSee(true);
    prop->SetHiddenInGame(true);
    return prop;
}
struct FPreparedArena
{
    UE::Tasks::TTask<TSharedPtr<Volga::Play::Arena>> Loading;
};
bool AWorksSite::EnterDistrict()
{
    if(!Preparing || Land)return false;
    Land=Preparing->Loading.GetResult();
    Preparing.Reset();
    return Land && Land->district==DistrictId;
}
void AWorksSite::ConstructSite(int32 district,bool playing)
{
    using namespace Volga;
    const double stamp=FPlatformTime::Seconds();
    Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Matte.M_Matte"));
    auto* dome=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Horizon.M_Horizon"));
    auto* glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Glow.M_Glow"));
    Hot=glow;
    Soot=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Soot.M_Soot"));
    auto* damp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Workshop.M_Workshop"));
    auto* water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Water.M_Water"));
    auto* rain=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Rain.M_Rain"));
    Works site;
    site.collapseSite=House.IsValid();
    site.Build(district);
    DistrictId=site.district;
    if(playing)
    {
        Land=MakeShared<Volga::Play::Arena>();
        Land->Build(site);
    }
    ShotSurface=MakeShared<Arsenal::FSurface>();
    ShotSurface->Build(site.main);
    const size_t geometry=site.main.indices.size(),vertices=site.main.vertices.size();
    site.runoff[0]=site.Mark();
    auto pools=MakeRunoff(site.main,DistrictId);
    site.runoff[1]=site.Mark();
    Weather=MakeShared<FWorksWeather>();
    Weather->Rain.Project(site.main);
    auto drops=Weather->Rain.MakeDrizzle();
    SurfaceCount=int32((site.main.indices.size()+site.distant.indices.size()+site.people.indices.size()+
        site.sky.indices.size()+site.glow.indices.size()+drops.indices.size()+pools.indices.size())/3);
    SolidCount=int32(site.solid.indices.size()/3);
    auto plumes=Weather->Init(site.vents);
    SurfaceCount+=int32((plumes.indices.size()+site.hoist.indices.size())/3);
    Smoke=Upload(*this,plumes,Paint,false,false,true);
    Hook=Upload(*this,site.hoist,Paint,true,false,true);
    if(House)House->Init(*this,site,damp);
    Batches=UploadCells(*this,site.main,damp)+8;
    if(House)
    {
        House->Wet=water;
        House->WaterBase=MakeSection(pools,water,false);
        House->Shell->pools=MoveTemp(pools);
    }
    else Upload(*this,pools,water,false);
    if (auto* sheet=Upload(*this,drops,rain,false)) sheet->SetBoundsScale(2.6f);
    Upload(*this,site.solid,Paint,false,true);
    Upload(*this,site.distant,Paint,false);
    Upload(*this,site.sky,dome,false);
    Upload(*this,site.glow,glow,false);
    Figures=Upload(*this,site.people,Paint,true);
    auto* light=NewObject<UDirectionalLightComponent>(this);
    light->SetMobility(EComponentMobility::Movable);
    light->SetWorldRotation(FRotator(-36.,38.,0.));
    light->SetLightColor(FLinearColor(.887f,.918f,1.f));
    light->SetIntensity(1.34f);
    light->SetLightSourceAngle(14.f);
    light->SetDynamicShadowDistanceMovableLight(8350.f);
    light->SetDynamicShadowCascades(4);
    light->SetShadowBias(.38f);
    light->ContactShadowLength=.019f;
    light->RegisterComponent();

    auto* fog=NewObject<UExponentialHeightFogComponent>(this);
    fog->SetFogInscatteringColor(FLinearColor(.361f,.419f,.473f));
    fog->SetFogDensity(.197f);
    fog->SetFogHeightFalloff(.086f);
    fog->SetStartDistance(1550.f);
    fog->SetFogCutoffDistance(16500.f);
    fog->SetDirectionalInscatteringColor(FLinearColor(.068f,.066f,.054f));
    fog->SetDirectionalInscatteringStartDistance(1120.f);
    fog->SetDirectionalInscatteringExponent(5.f);
    fog->SetVolumetricFog(false);
    fog->RegisterComponent();

    auto* ambient=NewObject<USkyLightComponent>(this);
    ambient->SetMobility(EComponentMobility::Movable);
    ambient->SetRealTimeCapture(false);
    ambient->SetWorldLocation({0.,0.,1665.});
    ambient->SkyDistanceThreshold=22000.f;
    ambient->SetLowerHemisphereColor(FLinearColor(.09f,.094f,.114f));
    ambient->SetIntensity(1.39f);
    ambient->RegisterComponent();
    ambient->RecaptureSky();
    for(const auto& lamp:site.lights)
    {
        auto* bulb=NewObject<UPointLightComponent>(this);
        bulb->SetMobility(EComponentMobility::Movable);
        bulb->SetLightColor(Rgb(lamp.color));
        bulb->SetCastShadows(false);
        bulb->SetIntensityUnits(ELightUnits::Candelas);
        bulb->SetIntensity(lamp.power*(lamp.at.z<0.?.015f:.053f));
        bulb->SetSourceRadius(33.f);
        bulb->SetAttenuationRadius(lamp.radius*100.f);
        bulb->SetWorldLocation(Axis(lamp.at)*100.);
        bulb->RegisterComponent();
        if(House && lamp.support>=0)House->Lamps.Emplace(bulb,lamp.support);
        else if(House && Volga::Breakage::OnBuilding(Volga::Breakage::SideOf(lamp.at),lamp.at))
        {
            using namespace Volga::Breakage;
            const auto layer=lamp.at.z<2.577?Lower:lamp.at.z<3.338?Deck:lamp.at.z<6.346?Room:Roof;
            const auto h=SideOf(lamp.at);
            House->Lamps.Emplace(bulb,Volga::Breakage::Piece(h,Id(Nearest(Orient(h,lamp.at).x),layer,RowAt(Orient(h,lamp.at).y))));
        }
    }
    if(!playing && !FParse::Param(FCommandLine::Get(),TEXT("WorksViews"))
        && !FParse::Param(FCommandLine::Get(),TEXT("WorksReview"))
        && !FParse::Param(FCommandLine::Get(),TEXT("WorksWalk"))
        && !FParse::Param(FCommandLine::Get(),TEXT("WorksFilm")))
    {
        // The lobby already has the exact match geometry. Transfer it after
        // upload and prepare the same cover and walking grid as the server.
        // Cosmetic runoff added after the shot mesh is deliberately excluded.
        site.main.indices.resize(geometry);
        site.main.vertices.resize(vertices);
        Preparing=MakeShared<FPreparedArena>();
        TWeakPtr<FPreparedArena> ticket=Preparing;
        auto blocks=MakeShared<Works>();
        blocks->district=DistrictId;
        blocks->main=std::move(site.main);
        blocks->solid=std::move(site.solid);
        Preparing->Loading=UE::Tasks::Launch(UE_SOURCE_LOCATION,[ticket,blocks]()
        {
            TSharedPtr<Volga::Play::Arena> result;
            if(!ticket.IsValid())return result;
            result=MakeShared<Volga::Play::Arena>();
            result->Build(*blocks);
            return result;
        },UE::Tasks::ETaskPriority::BackgroundNormal);
    }
    BuildMs=(FPlatformTime::Seconds()-stamp)*1000.;
    UE_LOG(LogTemp,Display,TEXT("%s | %d triangles, %d collision, %d groups. %.1f ms"),UTF8_TO_TCHAR(Volga::Block(DistrictId).name),SurfaceCount,SolidCount,Batches,BuildMs);
}
