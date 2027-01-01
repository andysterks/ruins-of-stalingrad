#include "Desk/HouseSite.h"
#include "Desk/HouseSurface.h"
#include "Play/HouseWire.h"
#include "Components/PointLightComponent.h"
#include "Desk/DispatchGame.h"
#include "Combat/Surface.h"
#include "Sound/SoundBase.h"
#include "Async/Async.h"
#include "ProceduralMeshComponent.h"
#include <atomic>

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

namespace
{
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
// Only the game thread creates components. Until their contact tick they
// stay hidden and can be discarded if a faster strike overtakes the job.
struct FStreetUpload
{
    using Surface=UProceduralMeshComponent*;
    Surface Road=nullptr,Water=nullptr,Pile[HouseCount]{};
    TArray<TPair<int32,Surface>> Tiles;
    bool Uploaded=false;
    void Stage(FHouseSite& site,FHouseWorld& world)
    {
        Road=StagePaving(*site.Site,world.NextRoad,site.Damp,true);
        Water=StagePaving(*site.Site,world.NextWater,site.Wet,false);
        for(auto& tile:world.Tiles)Tiles.Emplace(tile.Index,StagePaving(*site.Site,tile.Mesh,site.Damp,true));
        world.Tiles.Empty();
        for(auto h:Both)Pile[h]=StagePaving(*site.Site,world.NextPile[h],site.Damp,true);
        Uploaded=true;
    }
    void Discard()
    {
        if(Road)Road->DestroyComponent();
        if(Water)Water->DestroyComponent();
        for(auto& tile:Tiles)if(tile.Value)tile.Value->DestroyComponent();
        for(auto* pile:Pile)if(pile)pile->DestroyComponent();
    }
    void Install(FHouseSite& site)
    {
        const auto replace=[](Surface& active,Surface part){
            if(active)active->DestroyComponent();
            active=part;
            if(active)active->SetHiddenInGame(false);
        };
        for(auto h:Both)if(Pile[h])replace(site.Piles[h],Pile[h]);
        if(Road || !Tiles.IsEmpty())
        {
            site.PavingBase->SetHiddenInGame(true);
            if(site.WaterBase)site.WaterBase->SetHiddenInGame(true);
            replace(site.PavingNow,Road);
            replace(site.WaterNow,Water);
            for(auto& tile:Tiles)
            {
                if(!site.GroundTiles.IsValidIndex(tile.Key))site.GroundTiles.SetNumZeroed(tile.Key+1);
                replace(site.GroundTiles[tile.Key],tile.Value);
            }
        }
    }
};

// Each job owns immutable state for precisely one simulation tick. New
// orders retain earlier jobs, replacing only the suffix they can change.
struct FHouseLoad
{
    using FWorldTask=TFuture<TSharedPtr<FHouseWorld>>;
    struct FStage
    {
        StreetFrame Frame;
        FWorldTask Job;
        TSharedPtr<std::atomic_bool> Cancel;
        FStreetUpload Upload;
        void Discard()
        {
            Cancel->store(true);
            Upload.Discard();
        }
    };
    TArray<FStage> Stages;
    int Next=0;
    void Abandon()
    {
        for(int i=Next;i<Stages.Num();++i)Stages[i].Discard();
        Stages.Reset();
        Next=0;
    }
    ~FHouseLoad()
    {
        for(int i=Next;i<Stages.Num();++i)Stages[i].Cancel->store(true);
    }
    void Schedule(const FHouseSite& site,bool routes)
    {
        TArray<TUniqueFunction<void(TSharedPtr<const FStreetSkin>&)>> build;
        const int cut=site.Trial.FirstImpactAfter(site.Presented);
        while(Stages.Num()>Next && Stages.Last().Frame.tick>=cut)
        {
            Stages.Last().Discard();
            Stages.Pop(EAllowShrinking::No);
        }
        if(Next)Stages.RemoveAt(0,Next,EAllowShrinking::No);
        Next=0;
        const int kept=Stages.Num()?Stages.Last().Frame.tick:site.Trial.time;
        auto previous=site.Trial.Ground();
        for(const auto& frame:site.Trial.Timeline())
        {
            if(frame.tick<=kept){previous=frame.ground;continue;}
            auto stop=MakeShared<std::atomic_bool>(false);
            TPromise<TSharedPtr<FHouseWorld>> result;
            Stages.Add({frame,result.GetFuture(),stop});
            build.Add([frame,previous,routes,stop,answer=MoveTemp(result)](TSharedPtr<const FStreetSkin>& snapshot)mutable{
                TSharedPtr<FHouseWorld> ready;
                if(!stop->load())
                {
                    const double start=FPlatformTime::Seconds();
                    ready=MakeShared<FHouseWorld>();
                    if(ready->Build(snapshot,frame,previous,routes,*stop))snapshot=ready->Skin;
                    else ready.Reset();
                    UE_LOG(LogTemp,Verbose,TEXT("HouseLab geometry tick %d in %.1f ms"),frame.tick,
                        1000.*(FPlatformTime::Seconds()-start));
                }
                answer.SetValue(MoveTemp(ready));
            });
            previous=frame.ground;
        }
        if(build.Num())Async(EAsyncExecution::Thread,[queue=MoveTemp(build),snapshot=site.Skin]()mutable{
            for(auto& job:queue)job(snapshot);
        });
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
    if(!Pending)return;
    auto& work=*Pending;
    if(!work.Stages.IsValidIndex(work.Next)){Pending.Reset();return;}
    auto& step=work.Stages[work.Next];
    if(Trial.time+(game.Online?0:1)<step.Frame.tick)
    {
        // Limit uploads to one at a time. None of the preview meshes
        // participate in collision, shadows or gameplay before the hit.
        if(Trial.time%5==0)
            for(int j=work.Next;j<work.Stages.Num();++j)
            {
                auto& future=work.Stages[j];
                if(future.Upload.Uploaded || !future.Job.IsReady())continue;
                future.Upload.Stage(*this,*future.Job.Get());
                break;
            }
        return;
    }
    // In a private room the server has already resolved the strike.
    // Never stall input or network intake for an unfinished local mesh.
    // Keep its old floor and render surfaces together until the swap.
    if(game.Online && !step.Job.IsReady()){++Deferred;return;}
    const double start=FPlatformTime::Seconds();
    auto ready=step.Job.Get();
    ++Swaps;
    if(game.Online)MaxSlip=FMath::Max(MaxSlip,Trial.time-step.Frame.tick);
    if(!Intact && !game.Online)
    {
        Intact=MakeShared<FHouseWorld>();
        Intact->Store(*Site);
    }
    if(!step.Upload.Uploaded)step.Upload.Stage(*this,*ready);
    ApplyFacade(step.Frame.walls,step.Frame.tram,step.Frame.holes);
    step.Upload.Install(*this);
    ready->Apply(*Site);
    if(game.Local)Trial.Replan(*game.Local);
    UE_LOG(LogTemp,Display,TEXT("HouseLab collision %d at %d, %.2f ms, %d nodes"),work.Next,step.Frame.tick,
        (FPlatformTime::Seconds()-start)*1000.,int(Site->Land->walk.nodes.size()));
    ++work.Next;
    if(work.Next>=work.Stages.Num())Pending.Reset();
    else if(game.Online && Trial.time>=work.Stages[work.Next].Frame.tick)Advance(game);
}

bool FHouseSite::Call(FGame& game,const Target& mark)
{
    if(!game.Local || !game.Local->state.Live() || !game.Local->state.men[game.Slot].Alive())return false;
    if(mark.source==Source::Charge && Trial.live && game.Local->state.InHome(game.Slot))return false;
    if(!Trial.Arm(mark,game.Slot))return false;
    Present(game);
    return true;
}

// Start the same visual, audio and collision timeline for a player or bot.
// No sounds from an enemy command radio carry across the map.
void FHouseSite::Present(FGame& game)
{
    const bool routes=!game.Online || FParse::Param(FCommandLine::Get(),TEXT("FullMatch"));
    if(!Pending)Pending=MakeShared<FHouseLoad>();
    Pending->Schedule(*this,routes);
    for(int i=0;i<Trial.Active();++i)
    {
        const auto& shot=Trial.StrikeAt(i);
        const auto& mark=shot.target;
        if(shot.number<=Presented)
        {
            // A faster impact can claim a piece an older order would
            // have released later. Never restart the older sound or fuse.
            const auto sync=[&](FStrikeView& fx){
                if(fx.Ordered && fx.Serial==shot.number)fx.Fall=shot.failure;
            };
            sync(*this);
            for(auto& view:ExtraViews)sync(*view);
            continue;
        }
        FStrikeView* track=this;
        if(Ordered && Trial.FindStrike(Serial))
        {
            track=nullptr;
            for(auto& view:ExtraViews)if(!view->Ordered || !Trial.FindStrike(view->Serial)){track=view.Get();break;}
            if(!track)
            {
                TSharedPtr<FStrikeView> view=MakeShared<FStrikeView>();
                AssetsReady&=view->InitView(*Site);
                track=view.Get();
                ExtraViews.Add(view);
            }
        }
        if(track->Ordered)track->ClearView();
        track->Serial=shot.number;
        track->Author=shot.author;
        track->Start(*this,shot.failure);
        track->Clock=shot.Seconds();
        track->Printed=track->Clock-(game.Online && shot.elapsed>=0?0.:.1);
        track->Ordered=true;
        if(track==this)ViewHouse=mark.side;
        if(shot.author==game.Slot)
        {
            if(Area)CloseChart(game);
            Hint=0.;Holding=false;
        }
        if(game.Online && shot.elapsed>=0)continue;
        if(shot.author==game.Slot)
            game.Stage->Sound(mark.source==Source::Charge?ECue::Case:ECue::Phone,.34f);
        else if(mark.source==Source::Charge)
        {
            const FVector at=Unreal(mark.point);
            game.Stage->Sound(ECue::Case,.31f,.86f,&at);
        }
        UE_LOG(LogTemp,Display,TEXT("HouseLab order %d at (%.2f,%.2f,%.2f) on seed %u. %d collision stages, %d concurrent"),
            int(mark.source),mark.point.x,mark.point.y,mark.point.z,Trial.seed,Pending->Stages.Num(),Trial.Active());
    }
    Presented=Trial.orders;
    if(Pending->Stages.IsEmpty())Pending.Reset();
}

// Only needed for a late join or an entire missed order. Load the last
// settled geometry directly instead of replaying historical airstrikes.
void FHouseSite::RestoreStreet(const Houses& homes,const Houses& ground,const Craters& holes,Tram::Mask lost)
{
    if(Pending)Pending->Abandon();
    Pending.Reset();
    Clear();
    ApplyFacade(homes,lost,holes);
    FHouseWorld world;
    const std::atomic_bool cancel{false};
    const StreetFrame settled{Trial.time,homes,ground,holes,lost,!holes.empty()};
    world.Build(BaseSkin,settled,{},FParse::Param(FCommandLine::Get(),TEXT("FullMatch")),cancel);
    FStreetUpload upload;
    upload.Stage(*this,world);
    upload.Install(*this);
    // RestoreStreet can be our very first change on a late join. Keep
    // the real starting street for reset, never the first damaged one.
    if(!Intact)
    {
        Intact=MakeShared<FHouseWorld>();
        Intact->Store(*Site);
    }
    world.Apply(*Site);
}

void FHouseSite::Receive(FGame& game,const Wire::HouseFrame& packet,const Round& state)
{
    const bool fresh=!Trial.live || packet.seed!=Trial.seed || int(state.tick)<Trial.time;
    const int progress=Trial.planting[game.Slot].ticks;
    int prior[HouseTrial::MaxActive]{};
    int incoming=0;
    for(size_t i=0;i<packet.active.size();++i)
    {
        const auto id=packet.active[i].number;
        const auto* old=fresh?nullptr:Trial.FindStrike(id);
        prior[i]=old?old->elapsed:-1;
        if(id>Presented)++incoming;
    }
    const bool missed=fresh || packet.orders!=Presented+incoming;
    if(!missed)
    {
        // Finish every pending geometry step through the new server tick,
        // including a last landing in the same packet as a new order.
        Trial.time=int(state.tick);
        Advance(game);
    }
    packet.Restore(Trial,state);
    SincePacket=0.;
    if(missed)
    {
        if(!fresh || !Trial.craters.empty() || Trial.tram || Trial.structures[West17].lost.any() ||
            Trial.structures[East16].lost.any() || Presented)
            RestoreStreet(Trial.structures,Trial.Ground(),Trial.craters,Trial.tram);
        Presented=0;
    }
    if(Presented!=Trial.orders)Present(game);
    for(int i=0;i<Trial.Active();++i)
    {
        auto& shot=Trial.StrikeAt(i);
        const int reached=shot.elapsed;
        if(missed || prior[i]<0)
        {
            if(shot.bricks.empty())shot.SeedBricks();
        }
        // Debris here is cosmetic. Only the authority can wound a player.
        const int first=missed?0:FMath::Max(0,prior[i]+1);
        for(int n=first;n<=reached;++n)
        {
            shot.elapsed=n;
            shot.MoveBricks(*Site->Land,nullptr);
        }
        shot.elapsed=reached;
    }
    if(!state.Live() || !state.men[game.Slot].Alive())
    {
        Holding=false;
        if(Area)CloseChart(game);
    }
    if(Holding && (Trial.releaseCharge&(1u<<game.Slot)))
    {
        Holding=false;
        Hint=2.3;
        Status=progress?TEXT("Planting interrupted  /  Charge kept"):TEXT("Hold 6 on a solid surface within 2.4 m");
    }
    if(Holding)
    {
        const int count=Trial.planting[game.Slot].ticks;
        if(!progress && count>0){Hint=0.;game.Stage->Sound(ECue::Case,.26f,.84f);}
        if(progress<79 && count>=79)game.Stage->Sound(ECue::Clip,.18f,.87f);
        if(progress<181 && count>=181)game.Stage->Sound(ECue::Pin,.19f,.83f);
    }
}

void FHouseSite::LoadSounds(FGame& game)
{
    const TCHAR* assets[]={TEXT("S_siren"),TEXT("S_engines"),TEXT("S_rupture"),TEXT("S_masonry"),TEXT("S_cracking"),TEXT("S_artillery"),TEXT("S_shellwind")};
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
    if(Area)CloseChart(game);
    Holding=Area=Valid=Paused=External=Ordered=false;
    ReleaseMouse=true;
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
        LoadSounds(game);
    }
    game.Stage->Hands.Stowing=false;
    game.Stage->News={};
    game.Simulate(0.);
    UE_LOG(LogTemp,Display,TEXT("HouseLab reset %u live %d goal %d position (%.2f, %.2f, %.2f)"),
        Trial.seed,int(combat),Number(Trial.house.goal),lead.pos.x,lead.pos.y,lead.pos.z);
}
}
