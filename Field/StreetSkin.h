#pragma once
#include "Art/Fracture.h"
#include <unordered_map>

namespace Volga::Field
{
// Workers prepare several collision steps ahead of a single impact. Only
// changed surfaces should consume per-step memory. Intact triangles and
// their ray trees are identical across all rooms, seeds and timelines.
class StreetSkin
{
    using View=std::shared_ptr<const Play::SightLines>;
    Breakage::Structure shell;
    Mesh fixed;
    View street;
    std::unordered_map<const Breakage::Fabric*,View> pieces;
    static View Trace(const Mesh& mesh)
    {
        auto view=std::make_shared<Play::SightLines>();
        view->Build(mesh);
        return view;
    }
    struct Surface
    {
        Mesh solid;
        View scene;
    };
    struct RoadSection
    {
        Breakage::RoadTile bounds;
        Breakage::Craters cuts;
        Surface surface;
    };
    static bool SameCuts(const Breakage::Craters& a,const Breakage::Craters& b)
    {
        return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
            [](const auto& u,const auto& v){return (u.spot-v.spot).Sq()==0. && u.radius==v.radius;});
    }
public:
    // One builder at a time processes a burst of frames. Reuse the
    // current road and rubble only inside that burst. Jobs for a different
    // match, or the next blast, start with a fresh cache.
    struct Burst
    {
        bool building=false; // Protected by the StreetWorks queue mutex.
        Surface road,debris[Breakage::HouseCount];
        std::vector<RoadSection> sections;
        Breakage::Craters cuts;
        Breakage::Houses piles{};
    };
    StreetSkin()
    {
        Works district;
        district.collapseSite=true;
        district.Build(Tenements);
        shell.Split(district);
        fixed=std::move(district.solid);
        street=Trace(district.main);
        const auto cache=[this](Breakage::Fabric& item){
            pieces.emplace(&item,Trace(item.main));
            item.main={};
            item.glow={};
        };
        cache(shell.line);
        for(auto& panel:shell.wagon)cache(panel);
        for(auto& bay:shell.part)cache(bay);
        shell.pools={};
    }
    StreetSkin(const StreetSkin&)=delete;
    StreetSkin& operator=(const StreetSkin&)=delete;
    void Build(Play::Arena& level,const Breakage::Houses& walls,const Breakage::Houses& ground,
        const Breakage::Craters& holes,Tram::Mask tram,Burst* burst=nullptr) const
    {
        level.district=Tenements;
        level.tramStarts=true;
        auto solid=fixed;
        level.scene.Include(street);
        const auto include=[&](Surface* saved,bool dirty,auto make){
            Surface scratch;
            auto& layer=saved?*saved:scratch;
            if(dirty || !layer.scene)
            {
                layer={};
                auto source=make();
                layer.scene=Trace(source.main);
                layer.solid=std::move(source.solid);
            }
            solid.Append(layer.solid,{});
            level.scene.Include(layer.scene);
        };
        const bool different=burst && !SameCuts(holes,burst->cuts);
        if(burst && !holes.empty())
        {
            // Rebuild triangles and the bullet ray tree only for tiles
            // within reach of a changed crater. The room owns its cache.
            // Existing jobs keep immutable views of the previous street.
            if(burst->sections.empty())
            {
                const auto box=Breakage::RoadTile::Entire();
                constexpr int size=8;
                for(int y=box.bottom;y<box.top;y+=size)for(int x=box.left;x<box.right;x+=size)
                    burst->sections.push_back({{x,y,std::min(x+size,box.right),std::min(y+size,box.top)},{},{}});
            }
            Breakage::Craters local;
            for(auto& tile:burst->sections)
            {
                bool dirty=false;
                if(different || !tile.surface.scene)
                {
                    local.clear();
                    for(const auto& c:holes)if(tile.bounds.Affected(c))local.push_back(c);
                    dirty=!SameCuts(local,tile.cuts);
                    if(dirty)tile.cuts=local;
                }
                include(&tile.surface,dirty,[&]{return tile.bounds.Form(tile.cuts);});
            }
            include(&burst->road,different,[&]{
                Breakage::Fabric decor;
                shell.DressRoad(decor,holes);
                return decor;
            });
        }
        else include(burst?&burst->road:nullptr,different,[&]{return shell.Pavement(holes);});
        if(different)burst->cuts=holes;
        shell.Standing(walls,tram,[&](const Breakage::Fabric& item){
            solid.Append(item.solid,{});
            level.scene.Include(pieces.at(&item));
        });
        if(tram)include(nullptr,true,[&]{return Breakage::Wreck(tram,holes);});
        for(auto h:Breakage::Both)if(ground[h].lost.any())
        {
            const auto& pile=ground[h];
            const auto* prior=burst?&burst->piles[h]:nullptr;
            const bool changed=prior && (prior->seed!=pile.seed || prior->lost!=pile.lost || prior->count!=pile.count);
            include(burst?&burst->debris[h]:nullptr,changed,[&]{return Breakage::Debris(h,pile);});
            if(burst)burst->piles[h]=pile;
        }
        level.floor.Build(solid,level.Info());
        level.walk.Build(level.floor,level.Info());
    }
};
}
