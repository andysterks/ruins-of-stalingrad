#include "Art/Fracture.h"

namespace Volga::Breakage
{
namespace
{
// Radii are the bank-to-centre distances. Keep the surface continuous
// across neighbouring bomb holes. A second pass can cut away an old lip.
constexpr double CraterReach=1.51,CellMargin=1.43;
struct Earth
{
    std::span<const Crater> holes;
    bool Near(Vec p,double margin=0.) const
    {
        for(const auto& h:holes)
            if((p-h.spot).FlatSq()<Square(h.radius*CraterReach+margin))return true;
        return false;
    }

    static double Foundation(Vec p)
    {
        // Keep the house floors, tram and both protected ends on solid ground.
        const auto rectangle=[](double u,double v){return std::max({0.,u,v});};
        const double building=rectangle(std::abs(p.x)-19.,std::abs(std::abs(p.y)-17.79)-5.6);
        const double tram=rectangle(std::abs(p.x-5.66)-5.0,std::abs(p.y-3.42)-1.13);
        const double boundary=std::min(31.79-std::abs(p.x),42.79-std::abs(p.y));
        const double stairs=rectangle(std::abs(std::abs(p.x)-16.62)-1.29,std::abs(std::abs(p.y)-26.)-3.43);
        double pole=100.;
        for(double x:{-28.,-11.,10.7,28.})for(double y:{6.67,-6.74})
            pole=std::min(pole,(p-Vec{x,y,0.}).FlatSq());
        const auto& map=Block(Tenements,true);
        const double pad=std::sqrt(std::min((p-map.Home(1)).FlatSq(),(p-map.Home(0)).FlatSq()))-5.66;
        return std::max(0.,std::min({building,tram,boundary,pad,stairs,std::sqrt(pole)-.16}));
    }

    double Elevation(Vec q,double& nearest) const
    {
        double floor=0.,rim=0.;
        nearest=9.;
        for(const auto& hole:holes)
        {
            const auto d=q-hole.spot;
            if(d.FlatSq()>Square(hole.radius*1.50))continue;
            const double raw=std::sqrt(d.FlatSq())/hole.radius;
            const double a=std::atan2(d.y,d.x);
            const double shape=.033*std::cos(4.*a+hole.spot.y)+.022*std::sin(7.*a+hole.spot.x);
            const double r=raw*(1.+shape*Smooth(0.,.83,raw));
            nearest=std::min(nearest,r);
            const double depth=hole.radius<2.?.263:.344;
            const double bowl=-depth*hole.radius*(1.-Smooth(.061,1.02,r));
            const double crest=hole.radius*(.082+.019*std::sin(6.*a+.42)+.012*std::sin(11.*a))*
                Smooth(.67,.98,r)*(1.-Smooth(.98,1.405,r));
            floor=std::min(floor,bowl);
            rim=std::max(rim,crest);
        }
        if(nearest>=1.41)return 0.;
        const double relief=floor+rim*Smooth(.62,.99,nearest);
        const double safe=Foundation(q);
        return Clamp(relief,-safe*.68,safe*.32);
    }
    Vec Point(double x,double y) const
    {
        double r;
        return {x,y,Elevation({x,y,0.},r)};
    }

    // Loose papers, cobbles and puddles in a blast footprint are thrown
    // clear. They never remain as flat, bullet-stopping surfaces overhead.
    void Keep(Mesh& out,const Mesh& src) const
    {
        const int base=int(out.vertices.size());
        out.vertices.insert(out.vertices.end(),src.vertices.begin(),src.vertices.end());
        for(size_t i=0;i<src.indices.size();i+=3)
        {
            const int a=src.indices[i],b=src.indices[i+1],c=src.indices[i+2];
            if(!Near(src.vertices[a].Point()) && !Near(src.vertices[b].Point()) &&
                !Near(src.vertices[c].Point()))out.Face(base+a,base+b,base+c);
        }
    }

    void Rails(Mesh& dst) const
    {
        // Short lengths of exposed steel bend into the banks. Leave a
        // break and scattered sleepers where the track has been torn out.
        Random dice{717u};
        for(int i=0;i<93;++i)
        {
            const double x=-31.43+.68*i;
            const auto a=Point(x,2.15),b=Point(x,4.69);
            if(std::min({a.z,b.z,Point(x,3.42).z})<-.123)continue;
            dst.Beam(a-Up*.024,b-Up*.024,.227,.122,Tint(0x594f45,dice.Range(.78,1.16)));
        }
        for(double y:{2.7025,4.1375})
        {
            auto a=Point(-31.76,y);
            for(int i=1;i<=128;++i)
            {
                const auto b=Point(-31.76+i*(63.52/128.),y);
                if(std::min(a.z,b.z)>-.42)
                {
                    dst.Beam(a+Up*.067,b+Up*.067,.091,.117,Iron);
                    dst.Beam(a+Up*.126,b+Up*.126,.112,.029,Metal);
                }
                a=b;
            }
        }
    }
};
}

double Grade(Vec p,std::span<const Crater> holes)
{
    double nearest;
    return Earth{holes}.Elevation(p,nearest);
}

Mesh Structure::Water(std::span<const Crater> holes) const
{
    Mesh result;
    Earth{holes}.Keep(result,pools);
    return result;
}

Fabric Structure::Pavement(std::span<const Crater> holes) const
{
    if(holes.empty())
    {
        auto base=road;
        base.main.Append(grit.main,{});
        base.main.Append(track.main,{});
        for(const auto& item:props)
        {
            base.main.Append(item.main,{});
            base.solid.Append(item.solid,{});
        }
        return base;
    }
    auto terrain=RoadTile::Entire().Form(holes);
    DressRoad(terrain,holes);
    return terrain;
}

RoadTile RoadTile::Entire()
{
    const auto& map=Block(Tenements,true);
    return {int(map.west),int(-map.depth),int(map.east),int(map.depth)};
}

bool RoadTile::Affected(const Crater& hole) const
{
    // Bound every cell centre tested by Form, including the rim beyond
    // the bowl. Keep exact cut coordinates for the shared edge vertices.
    const auto& p=hole.spot;
    const double dx=p.x-Clamp(p.x,left+1.,right-1.);
    const double dy=p.y-Clamp(p.y,bottom+1.,top-1.);
    return dx*dx+dy*dy<=Square(hole.radius*CraterReach+CellMargin);
}

Fabric RoadTile::Form(std::span<const Crater> holes) const
{
    const Earth earth{holes};
    Fabric terrain;
    auto& view=terrain.main;
    auto& floor=terrain.solid;
    constexpr Color original=0x71675f;
    // Rebuild on the existing background work queue, never per frame.
    // Undisturbed 2 m cells each need just two large triangles.
    for(int y=bottom;y<top;y+=2)
    for(int x=left;x<right;x+=2)
    {
        const double l=x,b=y;
        if(!earth.Near({l+1.,b+1.,0.},CellMargin))
        {
            for(auto dest:{&view,&floor})dest->Quad({l,b,0.},{l+2.,b,0.},{l+2.,b+2.,0.},{l,b+2.,0.},original);
            continue;
        }
        Random dice{(uint32_t(x+35)*36812659u+uint32_t(y+44)*16069651u)|1u};
        constexpr int cells=9;
        Vec row[cells+1][cells+1];
        for(int i=0;i<=cells;++i)
        for(int j=0;j<=cells;++j)
            row[i][j]=earth.Point(l+i*(2./cells),b+j*(2./cells));
        const auto tri=[&](Vec a,Vec u,Vec v){
            const auto mid=(a+u+v)*(1./3.);
            double r;
            earth.Elevation(mid,r);
            const auto col=r<.58?Mix(0x302d2a,0x47382e,r/.58):
                r<1.?Mix(0x47382e,0x77604b,(r-.58)/.42):Mix(0x725d4c,original,Smooth(1.,1.4,r));
            view.Tri(a,u,v,r>1.39?original:Tint(col,dice.Range(.898,1.081)));
            floor.Tri(a,u,v,0);
            if(r<.568 || r>1.41 || dice.Unit()>.164 || Earth::Foundation(mid)<.18)return;
            const double size=dice.Range(.049,.228)*(1.-Smooth(1.14,1.48,r));
            const auto tone=Mix(0x433931,dice.Unit()<.5?0xa88a71:original,dice.Unit());
            if(size>.11 && dice.Unit()<.38)
            {
                const Vec tip=Direction(dice.Unit()*Pi)*size;
                view.Beam(mid-tip+Up*(size*.19),mid+tip-Up*.015,size*1.29,size*.61,tone);
            }
            else view.Stone(mid,{size,size*.81,size*.59},tone,dice,5);
        };
        for(int i=0;i<cells;++i)for(int j=0;j<cells;++j)
        {
            const auto a=row[i][j],u=row[i+1][j],v=row[i+1][j+1],d=row[i][j+1];
            if((i+j)&1){tri(a,u,v);tri(a,v,d);}
            else {tri(a,u,d);tri(u,v,d);}
        }
    }
    return terrain;
}

void Structure::DressRoad(Fabric& terrain,std::span<const Crater> holes) const
{
    const Earth earth{holes};
    auto& view=terrain.main;
    auto& floor=terrain.solid;
    earth.Keep(view,grit.main);
    for(const auto& item:props)
    {
        // Clear whole loose objects when their base loses support. Avoid
        // leftover triangles or solid collision in mid-air at the old grade.
        bool gone=false;
        for(const auto& v:item.main.vertices)
        {
            const auto p=v.Point();
            if(p.z>.51 || !earth.Near(p))continue;
            double nearest;
            if(earth.Elevation(p,nearest)<-.08 || nearest<.83){gone=true;break;}
        }
        if(gone)continue;
        view.Append(item.main,{});
        floor.Append(item.solid,{});
    }
    if(std::any_of(holes.begin(),holes.end(),[](const Crater& c){return std::abs(c.spot.y-3.42)<c.radius*1.51+1.38;}))
        earth.Rails(view);
    else view.Append(track.main,{});
}
}
