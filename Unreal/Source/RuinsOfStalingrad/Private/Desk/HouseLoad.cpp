#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include "Combat/Surface.h"
#include "Sound/SoundBase.h"
#include "Tasks/Task.h"
#include "ProceduralMeshComponent.h"
#include <atomic>

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

namespace
{
// The expensive vertex conversion is independent of UObjects. Run it on
// the same worker as pathfinding. The game thread uploads the hidden
// components during the aircraft approach and swaps them at contact.
void PreparePaving(const Mesh& src,FProcMeshSection& dest)
{
    dest.bEnableCollision=false;
    dest.ProcVertexBuffer.Reserve(int32(src.vertices.size()));
    for(const auto& v:src.vertices)
    {
        auto& out=dest.ProcVertexBuffer.AddDefaulted_GetRef();
        out.Position=Unreal(v.Point())*100.;
        out.Normal=Unreal(v.Normal());
        const auto axis=FMath::Abs(out.Normal.Z)<.99?FVector::UpVector:FVector::RightVector;
        out.Tangent=FProcMeshTangent(FVector::CrossProduct(out.Normal,axis).GetSafeNormal(),false);
        out.Color=FLinearColor::FromSRGBColor(FColor(uint8(v.color>>16),uint8(v.color>>8),uint8(v.color))).ToFColor(false);
        out.UV0={v.u,v.v};
        out.UV1={v.z,v.nz};
        dest.SectionLocalBox+=out.Position;
    }
    dest.ProcIndexBuffer.Reserve(int32(src.indices.size()));
    for(size_t i=0;i<src.indices.size();i+=3)
    {
        dest.ProcIndexBuffer.Add(src.indices[i]);
        dest.ProcIndexBuffer.Add(src.indices[i+2]);
        dest.ProcIndexBuffer.Add(src.indices[i+1]);
    }
}
UProceduralMeshComponent* StagePaving(AWorksSite& owner,FProcMeshSection& src,UMaterialInterface* material,bool shadow)
{
    if(!src.ProcIndexBuffer.Num())return nullptr;
    auto* surface=NewObject<UProceduralMeshComponent>(&owner);
    surface->SetMobility(EComponentMobility::Movable);
    surface->SetCanEverAffectNavigation(false);
    surface->SetGenerateOverlapEvents(false);
    surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    surface->SetCastShadow(shadow);
    surface->SetMaterial(0,material);
    surface->SetHiddenInGame(true);
    surface->SetProcMeshSection(0,src);
    surface->RegisterComponent();
    src.Reset();
    return surface;
}
}
struct FHouseWorld
{
    Arena District;
    FProcMeshSection NextRoad,NextWater;
    TSharedPtr<Arsenal::FSurface> Contacts;
    void Store(AWorksSite& site)
    {
        District=MoveTemp(*site.Land);
        Contacts=MoveTemp(site.ShotSurface);
    }
    void Apply(AWorksSite& site)
    {
        // Match and Observer retain references to the same Arena.
        *site.Land=MoveTemp(District);
        site.ShotSurface=MoveTemp(Contacts);
    }
};

// The radio delay is preparation time. Workers own the immutable source
// geometry and value data only. Leaving the playtest cancels queued work.
struct FHouseLoad
{
    using FWorldTask=UE::Tasks::TTask<TSharedPtr<FHouseWorld>>;
    struct FStage
    {
        int Tick;
        FWorldTask Job;
        bool Paving=false;
        UProceduralMeshComponent *Road=nullptr,*Water=nullptr;
        void Stage(FHouseSite& site)
        {
            auto world=Job.GetResult();
            Road=StagePaving(*site.Site,world->NextRoad,site.Damp,true);
            Water=StagePaving(*site.Site,world->NextWater,site.Wet,false);
        }
    };
    void Abandon()
    {
        Cancel->store(true);
        for(int i=Next;i<Stages.Num();++i)
        {
            if(Stages[i].Road)Stages[i].Road->DestroyComponent();
            if(Stages[i].Water)Stages[i].Water->DestroyComponent();
        }
    }
    TArray<FStage> Stages;
    int Next=0;
    TSharedPtr<std::atomic_bool> Cancel=MakeShared<std::atomic_bool>(false);
    ~FHouseLoad(){Cancel->store(true);}
    FHouseLoad(const FHouseSite& site)
    {
        const auto side=site.Fall.strike.side;
        auto scars=site.Trial.craters;
        for(const auto& frame:site.Fall.Timeline())
        {
            // Each rebuilt district includes the other house exactly as it was
            // when the order was placed. The worker never reads the live match.
            auto walls=site.Trial.structures,ground=walls;
            walls[side]=frame.walls;
            ground[side]=frame.ground;
            for(const auto& c:site.Fall.cuts)if(c.tick==frame.tick)scars.push_back(c);
            auto prepare=[base=site.Block,shell=site.Shell,stop=Cancel,frame,walls,ground,scars]() -> TSharedPtr<FHouseWorld>
            {
                if(stop->load())return {};
                const double start=FPlatformTime::Seconds();
                Works district=*base;
                auto ready=MakeShared<FHouseWorld>();
                Mesh road;
                shell->Assemble(district,walls,ground,scars,frame.paving?&road:nullptr);
                if(frame.paving)
                {
                    PreparePaving(road,ready->NextRoad);
                    PreparePaving(shell->Water(scars),ready->NextWater);
                }
                ready->District.Build(district);
                if(stop->load())return {};
                ready->Contacts=MakeShared<Arsenal::FSurface>();
                ready->Contacts->Build(district.main);
                UE_LOG(LogTemp,Verbose,TEXT("HouseLab geometry tick %d in %.1f ms"),frame.tick,
                    1000.*(FPlatformTime::Seconds()-start));
                return ready;
            };
            // Two chains keep the processor available for movement and audio.
            const int i=Stages.Num();
            auto job=i<2 ? UE::Tasks::Launch(UE_SOURCE_LOCATION,MoveTemp(prepare),UE::Tasks::ETaskPriority::BackgroundNormal)
                : UE::Tasks::Launch(UE_SOURCE_LOCATION,MoveTemp(prepare),UE::Tasks::Prerequisites(Stages[i-2].Job),
                    UE::Tasks::ETaskPriority::BackgroundNormal);
            Stages.Add({frame.tick,MoveTemp(job),frame.paving});
        }
    }
};

// Check the hold after each simulation tick. A hit on the last tick still
// interrupts placement, and the first fuse tick starts on the following step.
void FHouseSite::FitCharge(FGame& game)
{
    const auto result=Trial.Plant(*game.Local,game.Slot,Direction(game.Aim.yaw,game.Aim.pitch));
    if(result==Placement::Working)
    {
        const int ticks=Trial.planting[game.Slot].ticks;
        if(ticks==1)
        {
            Hint=0.;
            game.Stage->Sound(ECue::Case,.26f,.84f);
        }
        if(ticks==79)game.Stage->Sound(ECue::Clip,.18f,.87f);
        if(ticks==181)game.Stage->Sound(ECue::Pin,.19f,.83f);
        return;
    }
    Holding=false;
    if(result==Placement::Ready)
    {
        const auto mark=Trial.planting[game.Slot].mark;
        if(Call(game,mark))return;
        Trial.Cancel();
    }
    Hint=2.3;
    Status=result==Placement::Invalid?TEXT("Hold 6 on a solid surface within 2.4 m"):
        TEXT("Planting interrupted  /  Charge kept");
}

void FHouseSite::Advance(FGame& game)
{
    if(!Pending || !Trial.busy)return;
    auto& work=*Pending;
    if(!work.Stages.IsValidIndex(work.Next)){Pending.Reset();return;}
    auto& step=work.Stages[work.Next];
    if(Trial.elapsed+1<step.Tick)
    {
        // Limit uploads to one at a time. None of the preview meshes
        // participate in collision, shadows or gameplay before the hit.
        if(Trial.elapsed<0 && Trial.elapsed%5==0)
            for(int j=work.Next;j<work.Stages.Num();++j)
            {
                auto& future=work.Stages[j];
                if(!future.Paving || future.Road || !future.Job.IsCompleted())continue;
                future.Stage(*this);
                break;
            }
        return;
    }
    const double start=FPlatformTime::Seconds();
    auto ready=step.Job.GetResult();
    if(!Intact)
    {
        Intact=MakeShared<FHouseWorld>();
        Intact->Store(*Site);
    }
    if(step.Paving)
    {
        if(!step.Road)step.Stage(*this);
        if(PavingNow)PavingNow->DestroyComponent();
        if(WaterNow)WaterNow->DestroyComponent();
        PavingBase->SetHiddenInGame(true);
        if(WaterBase)WaterBase->SetHiddenInGame(true);
        PavingNow=step.Road;
        WaterNow=step.Water;
        PavingNow->SetHiddenInGame(false);
        if(WaterNow)WaterNow->SetHiddenInGame(false);
    }
    ready->Apply(*Site);
    Trial.Replan(*game.Local);
    UE_LOG(LogTemp,Display,TEXT("HouseLab collision %d at %d, %.2f ms, %d nodes"),work.Next,step.Tick,
        (FPlatformTime::Seconds()-start)*1000.,int(Site->Land->walk.nodes.size()));
    ++work.Next;
    if(work.Next>=work.Stages.Num())Pending.Reset();
}

bool FHouseSite::Call(FGame& game,const Target& mark)
{
    if(!game.Local || !game.Local->state.Live() || !game.Local->state.men[game.Slot].Alive())return false;
    if(Trial.live && game.Local->state.InHome(game.Slot))return false;
    if(mark.source!=Source::Charge && !OpenSky(*Site->Land,game.Local->state.men[game.Slot].Eye()))return false;
    if(!Trial.Arm(mark,game.Slot))return false;
    Present(game);
    return true;
}

// Start the same visual, audio and collision timeline for a player or bot.
// No sounds from an enemy command radio carry across the map.
void FHouseSite::Present(FGame& game)
{
    const auto& mark=Trial.target;
    Start(Trial.failure);
    Pending=MakeShared<FHouseLoad>(*this);
    ViewHouse=mark.side;
    Clock=Trial.Seconds();
    Printed=Clock-.1;
    Ordered=true;
    Hint=0.;Area=Valid=Holding=false;
    if(Trial.author==game.Slot)
        game.Stage->Sound(mark.source==Source::Charge?ECue::Case:ECue::Phone,.34f);
    else if(mark.source==Source::Charge)
    {
        const FVector at=Unreal(mark.point);
        game.Stage->Sound(ECue::Case,.31f,.86f,&at);
    }
    UE_LOG(LogTemp,Display,TEXT("HouseLab order %d at (%.2f,%.2f,%.2f) on seed %u. %d collision stages"),
        int(mark.source),mark.point.x,mark.point.y,mark.point.z,Trial.seed,Pending->Stages.Num());
}

void FHouseSite::Reset(FGame& game,uint32 seed,bool combat)
{
    if(Pending)Pending->Abandon();
    Pending.Reset();
    if(Intact)
    {
        Intact->Apply(*Site);
        Intact.Reset();
    }
    Clear();
    Clock=Hint=0.;
    Camera=0;
    ViewHouse=West17;
    Holding=Area=Valid=Paused=External=Ordered=false;
    game.Controls={};
    game.Clean=false;
    game.Panel(EPage::Playing);
    game.LastSpawn=-1;
    game.Notice=game.Elapsed=game.ElapsedMatch=0.;
    game.Local=MakeShared<Match>(*Site->Land);
    Generation+=1000;
    Trial.Begin(*game.Local,seed,combat,Generation);
    const auto& lead=game.Local->state.men[game.Slot];
    game.Aim={lead.yaw,lead.pitch};
    game.Picture=MakeShared<Observer>(*Site->Land,game.Slot,false);
    game.Picture->Intake(game.Local->state,0);
    if(!game.Stage)
    {
        game.Stage=MakeShared<FFieldScene>();
        game.Stage->Init(game.Owner,game.Slot);
        const TCHAR* assets[]={TEXT("S_siren"),TEXT("S_engines"),TEXT("S_rupture"),TEXT("S_masonry"),TEXT("S_cracking")};
        static_assert(UE_ARRAY_COUNT(assets)==int(ECue::HouseCount)-int(ECue::Count));
        for(const TCHAR* name:assets)
        {
            const FString path=FString::Printf(TEXT("/Game/Ruins/%s.%s"),name,name);
            auto* sound=LoadObject<USoundBase>(nullptr,*path);
            if(!sound)
            {
                AssetsReady=false;
                UE_LOG(LogTemp,Error,TEXT("HouseLab missing sound %s"),name);
            }
            game.Owner.RangeAudio.Add(sound);
        }
    }
    game.Stage->Hands.Stowing=false;
    game.Stage->News={};
    game.Simulate(0.);
    UE_LOG(LogTemp,Display,TEXT("HouseLab reset %u live %d goal %d position (%.2f, %.2f, %.2f)"),
        Trial.seed,int(combat),Number(Trial.house.goal),lead.pos.x,lead.pos.y,lead.pos.z);
}
}
