#include "Play/Arena.h"
#include <fstream>
#include <iostream>

// Print maps are a survey of this revision's collision and routing data.
// The north-up axes, ground level and height cutoffs match DispatchMap.cpp.
namespace
{
using namespace Volga;
using namespace Volga::Play;
constexpr int Dots=8;
bool Sheet(const Arena& world,const std::string& base)
{
    const auto& map=world.Info();
    const int w=int(std::lround(2.*map.depth*Dots));
    const int h=int(std::lround((map.east-map.west)*Dots));
    std::ofstream meta(base+".csv"),plan(base+".grid",std::ios::binary);
    meta<<"sheet,"<<map.name<<","<<w<<","<<h<<","<<Dots<<"\n";
    const auto point=[&](const std::string& title,const Vec& p)
    {
        meta<<title<<","<<p.y+map.depth<<","<<map.east-p.x<<","<<p.z<<"\n";
    };
    for(int j=0;j<3;++j)point(map.places[j],map.pickups[j]);
    for(int team=0;team<2;++team)
    {
        const auto side=std::to_string(team);
        point("base"+side,map.Home(team));
        point("desk"+side,map.Desk(team));
        for(int j=0;j<3;++j)
        {
            const auto start=map.pickups[j];
            auto route=world.walk.Route(world.floor,start,map.Desk(team));
            if(!route.found || route.steps.empty())return false;
            Vec a=start;
            const auto label="path"+side+std::to_string(j);
            point(label,a);
            for(auto b:route.steps)
            {
                if(!world.floor.Path(a,b,FullHeight,.296))
                {
                    std::cerr<<"No clearance for "<<label<<" in "<<map.name<<" from "
                             <<a.x<<","<<a.y<<" to "<<b.x<<","<<b.y<<"\n";
                    return false;
                }
                point(label,b);
                a=b;
            }
            if((a-map.Desk(team)).Sq()>Square(.92))return false;
        }
    }
    for(int row=0;row<h;++row)for(int col=0;col<w;++col)
    {
        const Vec pos{map.east-(row+.5)/Dots,(col+.5)/Dots-map.depth,0.};
        const auto cell=world.floor.Room(pos,.73,.128);
        const double headroom=cell.ceiling-cell.floor;
        const int layer=(cell.floor< -1.5 || cell.floor>.704 || headroom<.691)?0:
            (headroom<1.73 || cell.floor>.29)?1:cell.ceiling<11.?2:3;
        plan.put(char(layer));
    }
    meta.flush();plan.flush();
    return bool(plan) && bool(meta);
}
}
int MapSheets(const std::string& root)
{
    for(int i=0;i<DistrictCount;++i)
    {
        Works work;
        work.Build(i);
        Arena world;
        world.Build(work);
        if(!Sheet(world,root+"/Sheet"+std::to_string(i)))return 1;
        std::cout<<world.Info().name<<" ground plan and six routes checked\n";
    }
    return 0;
}
