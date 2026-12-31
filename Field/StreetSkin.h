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
public:
    // A single worker processes an ordered burst of frames. Reuse the
    // current road and rubble only inside that burst. Jobs for a different
    // match, or the next blast, start with a fresh cache.
    struct Burst
    {
        Surface road,debris[Breakage::HouseCount];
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
        const bool different=burst && !std::equal(holes.begin(),holes.end(),burst->cuts.begin(),burst->cuts.end(),
            [](const auto& a,const auto& b){return (a.spot-b.spot).Sq()==0. && a.radius==b.radius;});
        include(burst?&burst->road:nullptr,different,[&]{return shell.Pavement(holes);});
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
