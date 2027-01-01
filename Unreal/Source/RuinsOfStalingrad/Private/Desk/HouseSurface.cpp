#include "Desk/HouseSurface.h"
#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include <mutex>

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

namespace
{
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

// Keep both trace types. Gameplay needs section ids, while body contact
// and effects also need nearest-triangle queries and local coordinates.
struct FTraces
{
    std::shared_ptr<SightLines> Scene;
    TSharedPtr<Arsenal::FSurface> Contacts;

    void Build(const Mesh& mesh)
    {
        Scene=std::make_shared<SightLines>();
        Scene->Build(mesh);
        Contacts=MakeShared<Arsenal::FSurface>();
        Contacts->Build(mesh);
    }
    void Add(FHouseWorld& world)const
    {
        world.District.scene.Include(Scene);
        world.Contacts->Include(Contacts);
    }
};
struct FLayer : FTraces
{
    Mesh Solid;
    static TSharedPtr<const FLayer> Make(Fabric data,FProcMeshSection* display=nullptr)
    {
        auto layer=MakeShared<FLayer>();
        layer->Build(data.main);
        layer->Solid=std::move(data.solid);
        if(display)PreparePaving(data.main,*display);
        return layer;
    }
    void Attach(FHouseWorld& world,Mesh& solid)const
    {
        Add(world);
        solid.Append(Solid,{});
    }
};
struct FFixedStreet
{
    TSharedPtr<const Structure> Shell;
    Mesh Main,Solid;
    FTraces District;
    TMap<const Fabric*,FTraces> Pieces;
    std::once_flag Prepared;

    // Several calls can arrive together. Only the first worker builds the
    // original district, individual wall panels and tram sections.
    void Prepare()
    {
        std::call_once(Prepared,[this]{
            District.Build(Main);
            Main={};
            Shell->Standing({},0,[this](const Fabric& piece){Pieces.Add(&piece).Build(piece.main);});
        });
    }
};
bool SameHoles(const Craters& a,const Craters& b)
{
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),[](const Crater& u,const Crater& v){
        return (u.spot-v.spot).Sq()==0. && u.radius==v.radius;
    });
}
struct FRoadCell
{
    RoadTile Bounds;
    Craters Holes;
    TSharedPtr<const FLayer> Layer;
};
}

// One immutable snapshot per staged hit. A cancelled prediction never
// changes the current street or a newer queue on another worker.
struct FStreetSkin
{
    TSharedPtr<FFixedStreet> Fixed;
    TArray<FRoadCell> Cells;
    Craters Cuts;
    TSharedPtr<const FLayer> Dress,Wagon,Piles[HouseCount];
    Tram::Mask Car=0;
    Houses Walls{},Rubble{};
};

TSharedPtr<const FStreetSkin> FHouseWorld::Original(const Works& works,const TSharedPtr<Structure>& shell)
{
    auto skin=MakeShared<FStreetSkin>();
    auto fixed=MakeShared<FFixedStreet>();
    fixed->Shell=shell;
    fixed->Solid=works.solid;
    fixed->Main=works.main;
    skin->Fixed=fixed;
    return skin;
}

bool FHouseWorld::Build(const TSharedPtr<const FStreetSkin>& previous,const StreetFrame& frame,
    const Houses& previousGround,bool routes,const std::atomic_bool& cancel)
{
    auto next=MakeShared<FStreetSkin>(*previous);
    auto& fixed=*next->Fixed;
    const auto& shell=*fixed.Shell;
    fixed.Prepare();
    if(cancel.load())return false;
    next->Walls=frame.walls;
    District.district=Tenements;
    District.tramStarts=true;
    Contacts=MakeShared<Arsenal::FSurface>();
    Mesh solid=fixed.Solid;
    fixed.District.Add(*this);

    // Reuse the server's exact two-metre floor cells. Group them into
    // render sections to avoid uploading the entire street on every hit.
    const bool changed=!SameHoles(frame.holes,next->Cuts);
    if(!frame.holes.empty())
    {
        if(next->Cells.IsEmpty())
        {
            const auto limits=RoadTile::Entire();
            constexpr int size=12;
            for(int y=limits.bottom;y<limits.top;y+=size)for(int x=limits.left;x<limits.right;x+=size)
                next->Cells.Add(FRoadCell{{x,y,std::min(x+size,limits.right),std::min(y+size,limits.top)},{},{}});
        }
        Craters local;
        for(int32 index=0;index<next->Cells.Num();++index)
        {
            auto& tile=next->Cells[index];
            if(changed || !tile.Layer)
            {
                local.clear();
                for(const auto& cut:frame.holes)if(tile.Bounds.Affected(cut))local.push_back(cut);
                if(!tile.Layer || !SameHoles(local,tile.Holes))
                {
                    if(cancel.load())return false;
                    tile.Holes=local;
                    FProcMeshSection* display=nullptr;
                    if(frame.paving)
                    {
                        auto& patch=Tiles.AddDefaulted_GetRef();
                        patch.Index=index;
                        display=&patch.Mesh;
                    }
                    tile.Layer=FLayer::Make(tile.Bounds.Form(local),display);
                }
            }
            tile.Layer->Attach(*this,solid);
        }
    }
    if(changed || !next->Dress)
    {
        Fabric dress;
        if(frame.holes.empty())dress=shell.Pavement({});
        else shell.DressRoad(dress,frame.holes);
        next->Dress=FLayer::Make(std::move(dress),frame.paving?&NextRoad:nullptr);
        next->Cuts=frame.holes;
    }
    next->Dress->Attach(*this,solid);
    if(frame.paving)PreparePaving(shell.Water(frame.holes),NextWater);
    if(cancel.load())return false;
    shell.Standing(frame.walls,frame.tram,[&](const Fabric& item){
        fixed.Pieces.FindChecked(&item).Add(*this);
        solid.Append(item.solid,{});
    });
    if(frame.tram)
    {
        if(changed || next->Car!=frame.tram || !next->Wagon)
            next->Wagon=FLayer::Make(Wreck(frame.tram,frame.holes));
        next->Car=frame.tram;
        next->Wagon->Attach(*this,solid);
    }
    for(auto h:Both)if(frame.ground[h].lost.any())
    {
        const auto& pile=frame.ground[h];
        auto& before=next->Rubble[h];
        const bool display=previousGround[h].lost!=pile.lost;
        if(display || !next->Piles[h] || before.lost!=pile.lost || before.seed!=pile.seed || before.count!=pile.count)
        {
            next->Piles[h]=FLayer::Make(Debris(h,pile),display?&NextPile[h]:nullptr);
            before=pile;
        }
        next->Piles[h]->Attach(*this,solid);
    }
    if(cancel.load())return false;
    District.floor.Build(solid,District.Info());
    if(cancel.load())return false;
    if(routes)District.walk.Build(District.floor,District.Info());
    Skin=next;
    return true;
}

bool CheckStreetSurface(const FHouseSite& site)
{
    const auto fail=[](const TCHAR* reason,int index=-1){
        UE_LOG(LogTemp,Error,TEXT("Street check failed: %s (%d)"),reason,index);
        return false;
    };
    if(!site.Skin || site.Pending || !site.Site->ShotSurface)return fail(TEXT("unfinished street"));
    const auto& skin=*site.Skin;
    const auto& trial=site.Trial;
    if(!SameHoles(skin.Cuts,trial.craters))return fail(TEXT("craters"));
    if(skin.Car!=trial.tram || site.CarMask!=trial.tram)return fail(TEXT("tram"));
    if(skin.Cells.Num()!=site.GroundTiles.Num())return fail(TEXT("tile count"),site.GroundTiles.Num());
    for(auto h:Both)
        if(skin.Walls[h].lost!=trial.structures[h].lost || skin.Rubble[h].lost!=trial.structures[h].lost)return fail(TEXT("building"),h);
    for(int32 n=0;n<skin.Cells.Num();++n)
    {
        // The installed render tile, gameplay ray and body-contact ray
        // must all reach the ground, including where two cut tiles meet.
        auto* component=site.GroundTiles[n];
        if(!component || !component->IsRegistered())return fail(TEXT("missing tile"),n);
        const auto* surface=component->GetProcMeshSection(0);
        if(!surface || !surface->ProcVertexBuffer.Num())return fail(TEXT("empty tile"),n);
        const auto& tile=skin.Cells[n];
        for(int i=0;i<3;++i)
        {
            const Vec origin{tile.Bounds.left+(i?1.411:.0001),
                tile.Bounds.bottom+(.153+.31*i)*(tile.Bounds.top-tile.Bounds.bottom),14.};
            Arsenal::FContact cosmetic{32.};
            Impact hit{32.};
            if(!site.Site->Land->scene.Ray(origin,-Up,hit) ||
                !site.Site->ShotSurface->Trace(Unreal(origin),-FVector::UpVector,cosmetic) ||
                FMath::Abs(hit.range-cosmetic.Distance)>.01)
            {
                UE_LOG(LogTemp,Error,TEXT("Street tile %d at (%.4f, %.4f) distances %.5f and %.5f"),
                    n,origin.x,origin.y,hit.range,cosmetic.Distance);
                return false;
            }
        }
    }
    return true;
}

void FHouseWorld::Store(AWorksSite& site)
{
    District=MoveTemp(*site.Land);
    Contacts=MoveTemp(site.ShotSurface);
    Skin=site.House->Skin;
}
void FHouseWorld::Apply(AWorksSite& site)
{
    // Match and Observer retain references to the same Arena.
    *site.Land=MoveTemp(District);
    site.ShotSurface=MoveTemp(Contacts);
    site.House->Skin=MoveTemp(Skin);
}
}
