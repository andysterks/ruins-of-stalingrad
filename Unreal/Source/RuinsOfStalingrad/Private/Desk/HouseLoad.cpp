#include "Desk/HouseSite.h"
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
    using FWorldTask=TFuture<TSharedPtr<FHouseWorld>>;
    struct FStage
    {
        int Tick;
        FWorldTask Job;
        bool Paving=false;
        UProceduralMeshComponent *Road=nullptr,*Water=nullptr;
        void Stage(FHouseSite& site)
        {
            auto world=Job.Get();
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
    FHouseLoad(const FHouseSite& site,bool routes)
    {
        TArray<TUniqueFunction<void()>> build;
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
            auto prepare=[base=site.Block,shell=site.Shell,stop=Cancel,frame,walls,ground,scars,routes]() -> TSharedPtr<FHouseWorld>
            {
                if(stop->load())return {};
                const double start=FPlatformTime::Seconds();
                Works district=*base;
                auto ready=MakeShared<FHouseWorld>();
                Mesh road;
                shell->Assemble(district,walls,ground,scars,frame.paving?&road:nullptr,frame.tram);
                if(frame.paving)
                {
                    PreparePaving(road,ready->NextRoad);
                    PreparePaving(shell->Water(scars),ready->NextWater);
                }
                ready->District.Build(district,routes);
                if(stop->load())return {};
                ready->Contacts=MakeShared<Arsenal::FSurface>();
                ready->Contacts->Build(district.main);
                UE_LOG(LogTemp,Verbose,TEXT("HouseLab geometry tick %d in %.1f ms"),frame.tick,
                    1000.*(FPlatformTime::Seconds()-start));
                return ready;
            };
            TPromise<TSharedPtr<FHouseWorld>> result;
            Stages.Add({frame.tick,result.GetFuture(),frame.paving});
            build.Add([job=MoveTemp(prepare),answer=MoveTemp(result)]()mutable{
                answer.SetValue(job());
            });
        }
        // Geometry can take seconds on a small CPU. Keeping this work off
        // the engine's shared task graph lets the mixer refill its voices
        // immediately, even on a 3-core client hearing the radio call.
        if(build.Num())Async(EAsyncExecution::Thread,[queue=MoveTemp(build)]()mutable{
            for(auto& job:queue)job();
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
    if(!Pending || !Trial.busy)return;
    auto& work=*Pending;
    if(!work.Stages.IsValidIndex(work.Next)){Pending.Reset();return;}
    auto& step=work.Stages[work.Next];
    if(Trial.elapsed+(game.Online?0:1)<step.Tick)
    {
        // Limit uploads to one at a time. None of the preview meshes
        // participate in collision, shadows or gameplay before the hit.
        if(Trial.elapsed%5==0)
            for(int j=work.Next;j<work.Stages.Num();++j)
            {
                auto& future=work.Stages[j];
                if(!future.Paving || future.Road || !future.Job.IsReady())continue;
                future.Stage(*this);
                break;
            }
        return;
    }
    const double start=FPlatformTime::Seconds();
    auto ready=step.Job.Get();
    if(!Intact && !game.Online)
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
    if(game.Local)Trial.Replan(*game.Local);
    UE_LOG(LogTemp,Display,TEXT("HouseLab collision %d at %d, %.2f ms, %d nodes"),work.Next,step.Tick,
        (FPlatformTime::Seconds()-start)*1000.,int(Site->Land->walk.nodes.size()));
    ++work.Next;
    if(work.Next>=work.Stages.Num())Pending.Reset();
    else if(game.Online && Trial.elapsed>=work.Stages[work.Next].Tick)Advance(game);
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
    const auto& mark=Trial.target;
    Start(Trial.failure);
    // Online bot navigation belongs to the host. The full-match exercise
    // also drives the local controls with a bot, so it needs routes too.
    const bool routes=!game.Online || FParse::Param(FCommandLine::Get(),TEXT("FullMatch"));
    Pending=MakeShared<FHouseLoad>(*this,routes);
    ViewHouse=mark.side;
    Clock=Trial.Seconds();
    Printed=Clock-.1;
    Ordered=true;
    if(Area && (!game.Online || Trial.author==game.Slot))CloseChart(game);
    Hint=0.;Holding=false;
    if(game.Online && Trial.elapsed>=0)return;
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

// Only needed for a late join or an entire missed order. Load the last
// settled geometry directly instead of replaying historical airstrikes.
void FHouseSite::RestoreStreet(const Houses& homes,const Craters& holes,Tram::Mask lost)
{
    if(Pending)Pending->Abandon();
    Pending.Reset();
    Clear();
    Trial.bricks.clear();
    Ordered=false;
    if(Laundry)Laundry->SetHiddenInGame(!LineAttached(homes));
    for(auto side:Both)
    {
        const auto& home=homes[side];
        if(!home.lost.any())continue;
        for(int part=0;part<Amount;++part)if(home.lost[part])
        {
            const int id=Breakage::Piece(side,part);
            if(Wall[id])Wall[id]->SetHiddenInGame(true);
            if(Bulbs[id])Bulbs[id]->SetHiddenInGame(true);
        }
        Piles[side]=Site->MakeSection(Debris(side,home).main,Damp);
    }
    for(const auto& lamp:Lamps)
        lamp.Key->SetVisibility(!homes[lamp.Value/Amount].lost[lamp.Value%Amount]);
    Works cut=*Block;
    Mesh road;
    SetCar(lost,holes);
    Shell->Assemble(cut,homes,homes,holes,holes.empty()?nullptr:&road,lost);
    if(!holes.empty())
    {
        FProcMeshSection paving,water;
        PreparePaving(road,paving);
        PreparePaving(Shell->Water(holes),water);
        PavingNow=StagePaving(*Site,paving,Damp,true);
        WaterNow=StagePaving(*Site,water,Wet,false);
        if(PavingNow)
        {
            PavingBase->SetHiddenInGame(true);
            PavingNow->SetHiddenInGame(false);
        }
        if(WaterBase)WaterBase->SetHiddenInGame(true);
        if(WaterNow)WaterNow->SetHiddenInGame(false);
    }
    FHouseWorld world;
    world.District.Build(cut,FParse::Param(FCommandLine::Get(),TEXT("FullMatch")));
    world.Contacts=MakeShared<Arsenal::FSurface>();
    world.Contacts->Build(cut.main);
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
    const bool fresh=!Trial.live || packet.seed!=Trial.seed;
    const bool start=packet.busy && (fresh || !Trial.busy || packet.orders!=Trial.orders);
    const int progress=Trial.planting[game.Slot].ticks;
    const int prior=start?-1:Trial.elapsed;
    // The last snapshot may have arrived just before the final damage stage.
    if(Trial.busy && (!packet.busy || start))
    {
        Trial.elapsed=Trial.failure.FinishTick();
        Advance(game);
        Trial.bricks.clear();
    }
    if(fresh || start || packet.orders!=Trial.orders)
    {
        bool reload=packet.holes.size()!=Trial.craters.size() || packet.tram!=Trial.tram ||
            (fresh && (!packet.holes.empty() || Trial.structures[West17].lost.any() || Trial.structures[East16].lost.any()));
        for(auto h:Both)reload|=packet.baseline[h].lost!=Trial.structures[h].lost;
        if(reload)RestoreStreet(packet.baseline,packet.holes,packet.tram);
    }
    packet.Restore(Trial,state);
    SincePacket=0.;
    if(start)
    {
        // Prepare every collision stage from its own pre-impact baseline,
        // even if this frame was received halfway through a four-bomb pass.
        Trial.SeedBricks();
        const auto current=Trial.structures;
        auto holes=MoveTemp(Trial.craters);
        Trial.structures=packet.baseline;
        Trial.craters=packet.holes;
        Present(game);
        Trial.structures=current;
        Trial.craters=MoveTemp(holes);
    }
    if(Trial.busy)
    {
        const int reached=Trial.elapsed;
        for(int step=FMath::Max(0,prior+1);step<=reached;++step)
        {
            Trial.elapsed=step;
            Advance(game);
            // Damage is exclusively authoritative. Reuse the same seeded
            // pieces and collision steps here only for the debris visuals.
            Trial.MoveBricks(*Site->Land,nullptr);
        }
        if(reached<0)Advance(game);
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
