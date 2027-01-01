#include "HouseRoom.h"
#include <bit>
#include <iostream>
#include <stdexcept>

namespace
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;
void Check(bool ok,const char* message)
{
    if(!ok)throw std::runtime_error(message);
}
void Coach()
{
    Works fixed;
    fixed.collapseSite=true;
    fixed.Build(Tenements);
    Arena first;
    first.Build(fixed,false);
    const auto spare=std::make_unique<Field::StreetWorks>();
    auto shell=std::make_unique<Structure>();
    shell->Split(fixed);
    const auto homes=Structures(732);
    for(int panel=0;panel<Tram::Count;++panel)
    {
        const auto& piece=shell->wagon[panel];
        Check(!piece.solid.indices.empty() && piece.main.anchors.size()==1 &&
            piece.main.anchors.front().part==panel+Amount,"missing tagged panel");
        Target placed{Source::Charge,Tram::Pivot(panel),Up,{},East16};
        placed.support=panel+Amount;
        const auto impact=Resolve(homes[East16],placed);
        Check(impact.changed.none() && Tram::Gone(impact.carriage.added,panel) && impact.cuts.empty(),
            "plant on exact tram component");
        for(int i=0;i<Tram::Count;++i)if(Tram::Gone(impact.carriage.added,i))
            Check(Tram::Bay(i)==Tram::Bay(panel),"charge spread to another section");
        const auto frames=impact.Timeline();
        Check(frames.size()==1 && frames[0].tram==impact.carriage.added && !frames[0].tick,"impact tick");
        const auto parts=shell->Fragments(impact);
        Check(!parts.empty() && parts.size()<=size_t(6*std::popcount(impact.carriage.added)),"bounded visual debris");
    }
    for(int i=0;i<Tram::Bays;++i)
    {
        Target dive;
        Check(Plot(first,homes,Source::Dive,Tram::At(Tram::Mid(i),0.,0.),dive) &&
            dive.support==Amount+Tram::Part(i,Tram::Lid),"cable should not intercept a roof mark");
        const auto hit=Resolve(homes[dive.side],dive);
        Check(Tram::Gone(hit.carriage.added,Tram::Part(i,Tram::Bed)) && !hit.changed.any() &&
            !Tram::Gone(hit.carriage.added,Tram::Nose(i<2?4:0)),"dive footprint");
    }
    Target pass{Source::Pass,Tram::At(-4.44,.46,3.37),Up,{},West17};
    pass.tail={Tram::At(0.,0.,3.62),Tram::At(4.46,0.,3.52),Vec{1.,-14.,7.24}};
    const auto mix=Resolve(homes[West17],pass);
    Check(mix.New(0,Roof) && !mix.carriage.At(-1) && mix.carriage.At(0)!=mix.carriage.At(7) &&
        mix.carriage.At(7)!=mix.carriage.At(14) && mix.carriage.At(14)==mix.carriage.At(21),
        "mixed pass, one impact at a time");
    Target battery{Source::Artillery,Tram::At(.27,.21,3.37),Up,{},East16};
    for(auto& p:battery.tail)p=battery.point;
    const auto shells=Resolve(homes[East16],battery).carriage;
    Check(Tram::Gone(shells.At(0),Tram::Part(2,Tram::Lid)) && !Tram::Gone(shells.At(HeavyInterval-1),Tram::Part(2,Tram::Bed)) &&
        Tram::Gone(shells.At(HeavyInterval),Tram::Part(2,Tram::Bed)),"artillery opens roof then drops section");
    battery.source=Source::Mortars;
    const auto small=Resolve(homes[East16],battery).carriage;
    Check(small.At(0)==Tram::Bit(Tram::Part(2,Tram::Lid)) && !Tram::Gone(small.At(500),Tram::Part(2,Tram::Bed)),
        "light shell leaves running gear intact");

    int rays=0;
    const auto ticket=std::make_shared<bool>(true);
    Tram::Mask lost=0;
    // Compare fresh client geometry against the server's immutable layers
    // after each hit. Include both frontages and the tram from each side.
    for(int i:{-1,2,0,4,1,3})
    {
        if(i>=0)
        {
            Target plate{Source::Charge,Tram::At(Tram::Mid(i),0.,.889),Up,{},East16};
            plate.support=Amount+Tram::Part(i,Tram::Bed);
            const auto strike=Resolve(homes[East16],plate,lost);
            Check(!(lost&strike.carriage.added),"duplicate fragments");
            lost=strike.carriage.At(0);
        }
        Arena check;
        {
            auto whole=fixed;
            shell->Assemble(whole,homes,homes,{},nullptr,lost);
            check.Build(whole,false);
        }
        auto live=spare->Prepare(0,homes,homes,{},ticket,lost).result.get();
        auto floor=spare->Original().floor;
        floor.Apply(spare->Original().floor,live->floor);
        Check(check.floor.Difference(floor).runs.empty(),"server movement differs from game");
        for(int k=0;k<64;++k)
        {
            const double x=-5.55+.176*k;
            for(int h=0;h<23;++h)for(double side:{1.,-1.})
            {
                const auto a=Tram::At(x,side*4.33,.094+.17*h);
                const auto dir=Unit(Tram::At(x+.071,0.,.133+.17*h)-a);
                Impact body{36.},peer{36.};
                const bool hit=check.scene.Ray(a,dir,body),same=live->scene.Ray(a,dir,peer);
                Check(hit==same && std::abs(body.range-peer.range)<.0001 && body.support==peer.support,
                    "server and desktop disagree on a ray");
                if(i<0)
                {
                    Impact prior{36.};
                    Check(first.scene.Ray(a,dir,prior)==hit && std::abs(body.range-prior.range)<.0001 &&
                        (body.support<Amount || body.support==prior.support),"first charge differs from later joins");
                }
                ++rays;
            }
        }
        if(lost==Tram::All)
        {
            for(int j=0;j<Tram::Bays;++j)
            {
                const auto a=Tram::At(Tram::Mid(j),-2.57,0.),b=Tram::At(Tram::Mid(j),2.57,0.);
                Check(floor.Path(a,b) && floor.Path(b,a) && check.scene.Clear(a+Up*1.4,b+Up*1.4),"indestructible remnant");
            }
        }
    }
    Check(lost==Tram::All,"whole coach can be demolished");
    // Flat pavement, craters and wreckage must all survive the server's
    // compressed patches. A later patch also has to clear the earlier one.
    auto rebuilt=spare->Original().floor;
    Craters holes;
    auto burst=std::make_shared<Field::StreetSkin::Burst>();
    bool moved=false;
    int groundRays=0;
    for(int count:{1,24,24,48,1,1,0})
    {
        holes.clear();
        for(int n=0;n<count;++n)
            holes.push_back({{-23.+6.*(n%8)+(n>=24?1.93:0.),-8.+9.*((n%24)/8),0.},n>=24?1.43:3.08,n});
        const auto mask=count?lost:0;
        if(count==1)
        {
            if(moved)holes.front().spot.y+=6.;
            moved=!moved;
        }
        auto source=fixed;
        shell->Assemble(source,homes,homes,holes,nullptr,mask);
        Arena client;
        client.Build(source,false);
        auto stage=spare->Prepare(0,homes,homes,holes,ticket,mask,burst).result.get();
        const auto& patch=stage->floor;
        Check(patch.Cost()<4u*1024*1024,"floor patch exceeds budget");
        rebuilt.Apply(spare->Original().floor,patch);
        Check(client.floor.Difference(rebuilt).runs.empty(),"changed floor patch does not reproduce client collision");
        // Aim on both sides of each cached road edge. A crater can
        // overlap another cut even when they lie in different tiles.
        const auto area=RoadTile::Entire();
        for(int x=area.left+8;x<area.right;x+=8)for(int y=area.bottom+8;y<area.top;y+=8)
        for(double dx:{-.011,.013})for(int j=-7;j<=7;++j)
        {
            const Vec from{x+dx,y+j*.47+.071,9.15};
            Impact full{15.},tiled{15.};
            const bool a=client.scene.Ray(from,-Up,full),b=stage->scene.Ray(from,-Up,tiled);
            Check(a==b && std::abs(full.range-tiled.range)<.0001,"crater seam differs between server and desktop");
            ++groundRays;
        }
    }
    std::cout<<"Tram: 24 exact charge anchors, 5 roof marks, mixed pass, batteries, "<<rays
        <<" shared ray checks, "<<groundRays<<" road edge checks, 5 two-way crossings after demolition\n";
}
}
int StreetCar()
{
    try{Coach();return 0;}
    catch(const std::exception& e){std::cerr<<"FAIL streetcar "<<e.what()<<"\n";return 1;}
}
