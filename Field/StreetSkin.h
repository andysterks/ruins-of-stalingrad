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
public:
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
        const Breakage::Craters& holes,Tram::Mask tram) const
    {
        level.district=Tenements;
        level.tramStarts=true;
        auto solid=fixed;
        level.scene.Include(street);
        const auto newLayer=[&](const Breakage::Fabric& surface){
            solid.Append(surface.solid,{});
            level.scene.Include(Trace(surface.main));
        };
        newLayer(shell.Pavement(holes));
        shell.Standing(walls,tram,[&](const Breakage::Fabric& item){
            solid.Append(item.solid,{});
            level.scene.Include(pieces.at(&item));
        });
        if(tram)newLayer(Breakage::Wreck(tram,holes));
        for(auto h:Breakage::Both)if(ground[h].lost.any())newLayer(Breakage::Debris(h,ground[h]));
        level.floor.Build(solid,level.Info());
        level.walk.Build(level.floor,level.Info());
    }
};
}
