#include "Play/Arena.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

using namespace Volga;
using namespace Volga::Play;
using Stopwatch=std::chrono::steady_clock;
namespace
{
int errors=0;
void Check(bool ok,const char* what)
{
    if(!ok){++errors;std::cerr<<"FAIL "<<what<<"\n";}
}
struct Chart
{
    static constexpr int size=576;
    std::vector<uint8_t> ink;
    Vec base;
    double r;
    Chart(const Arena& scene)
    {
        ink.resize(size*size*3);
        const auto& area=scene.Info();
        base=area.Center();
        r=(size-16)/std::max(area.east-area.west,2.*area.depth);
        for(int y=0;y<size;++y) for(int x=0;x<size;++x)
        {
            const auto p=base+Vec{(x-size*.5)/r,(size*.5-y)/r,.0};
            const auto space=scene.floor.Room(p,StairRise,.033);
            auto c=space.ceiling<1.2?0x92836b:space.ceiling<1.86?0x6c6758:space.ceiling<6.3?0x344645:0x1e2b2b;
            if(space.floor<-.8) c=0x1c3a50;
            if(space.floor>16.) c=0x0c1317;
            if(space.floor<NoFloor+.1) c=0x101418;
            Ink(x,y,c);
        }
    }
    void Ink(int x,int y,Color c)
    {
        if(x<0||x>=size||y<0||y>=size) return;
        int k=(y*size+x)*3;
        ink[k]=uint8_t(c>>16);ink[k+1]=uint8_t(c>>8);ink[k+2]=uint8_t(c);
    }
    void Spot(Vec p,int radius,Color c)
    {
        const int x=int(size*.5+(p.x-base.x)*r),y=int(size*.5-(p.y-base.y)*r);
        for(int u=-radius;u<=radius;++u) for(int v=-radius;v<=radius;++v)
            if(u*u+v*v<=radius*radius) Ink(x+u,y+v,c);
    }
    void Export(const std::string& path)
    {
        std::ofstream file(path,std::ios::binary);
        file<<"P6\n"<<size<<" "<<size<<"\n255\n";
        file.write(reinterpret_cast<const char*>(ink.data()),ink.size());
    }
};
void Routes(const Arena& world,const std::string& root)
{
    const auto& area=world.Info();
    auto plan=Chart(world);
    for(auto node:world.walk.nodes)
    {
        if(node.island!=world.walk.Largest) continue;
        if(node.p.z>1.9) plan.Spot(node.p,1,0xa0aa8f);
        else if(node.p.z<-1.) plan.Spot(node.p,1,0x488cbd);
    }
    for(int team=0;team<2;++team)
    {
        const Color color=team?0xf18468:0x5abaea;
        const auto home=area.Home(team),desk=area.Desk(team);
        plan.Spot(home,7,color);plan.Spot(desk,5,color);
        for(double dx:{-2.15,0.,2.15})
        {
            auto spawn=home+North*dx;
            Check(world.floor.CanStand(spawn),"home pad walkable");
            Check(world.walk.Find(spawn,.88,world.walk.Largest)>=0,"home pad on network");
            auto entry=area.Exit(team,dx);
            Check(world.floor.Path(spawn,entry),"walking forward clears shelter exit");
            Check((entry-home).FlatSq()>Square(5.66),"shelter exit leads out of safe zone");
            auto eye=spawn+Up*1.54;
            Check(world.scene.Clear(eye,entry+Up*1.54),"first view faces the door");
            for(auto strike:area.pickups)
                Check(!world.scene.Clear(eye,strike+Up*1.61),"pad screened from neutral ground");
        }
        Vec post=desk;
        Check(world.floor.CanStand(post),"home desk standable");
        std::cout<<"  "<<team<<" routes";
        for(auto point:area.pickups)
        {
            auto spot=point;
            const bool valid=world.floor.CanStand(spot);
            Check(valid,"pickup on walkable ground");
            Check(world.walk.Find(point,.965,world.walk.Largest)>=0,"pickup connected");
            auto path=world.walk.Route(world.floor,home,point);
            auto back=world.walk.Route(world.floor,point,desk);
            Check(path.found && back.found,"out and back");
            if(!path.found || !back.found) continue;
            Check((point-path.steps.back()).Length()<.9,"case reachable");
            Check((desk-back.steps.back()).Length()<.99,"desk reachable");
            std::cout<<" "<<int(path.cost)<<"/"<<int(back.cost);
            Vec from=home;
            for(Vec step:path.steps)
            {
                for(int j=0;j<38;++j) plan.Spot(from+(step-from)*(j/38.),1,color);
                from=step;
            }
            plan.Spot(point,5,0xffcf67);
        }
        std::cout<<"\n";
    }
    plan.Export(root+"/Map0"+std::to_string(world.district)+".ppm");
}
}
int Simulate(const std::string& test,const std::string& root);
int Rules();
int Contacts();
int Protocol();
int Prediction();
int Capacity(const std::string& root);
int MapSheets(const std::string& root);
int Returns();
int Collapse();
int Assault();
int Shelter();
int Siege(const std::string& argument);
int Openings();
int PrivateHouses();
int Mortars();
int Ruins();
int StreetCar();
int main(int argc,char** argv)
{
    if(argc<2) return 2;
    const std::string test=argv[1];
    const std::string root=argc>2?argv[2]:".";
    if(test=="capacity")return Capacity(root);
    if(test=="sheets")return MapSheets(root);
    if(test=="returns")return Returns();
    if(test=="collapse")return Collapse();
    if(test=="assault")return Assault();
    if(test=="shelter")return Shelter();
    if(test=="siege")return Siege(root);
    if(test=="private")return PrivateHouses();
    if(test=="mortars")return Mortars();
    if(test=="ruins")return Ruins();
    if(test=="tram")return StreetCar();
    if(test=="openings")return Openings();
    if(test=="rules")return Rules();
    if(test=="contacts")return Contacts();
    if(test=="wire")return Protocol();
    if(test=="delay")return Prediction();
    if(test!="routes") return Simulate(test,root);
    for(int district=0;district<DistrictCount;++district)
    {
        auto begin=Stopwatch::now();
        Works w;
        w.Build(district);
        Arena world;world.Build(w);
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(Stopwatch::now()-begin).count();
        std::cout<<world.Info().name<<" "<<world.walk.nodes.size()<<" nodes, "<<world.Cost()/1048576<<" MB, "<<ms<<" ms\n";
        Routes(world,root);
    }
    std::cout<<test<<" errors="<<errors<<"\n";
    return errors?1:0;
}
