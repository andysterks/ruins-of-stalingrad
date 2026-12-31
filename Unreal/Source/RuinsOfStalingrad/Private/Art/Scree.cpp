#include "Art/Fracture.h"

namespace Volga::Breakage
{
namespace
{
constexpr Color Clay[]={0x955244,0x654436,0x71453b,0xaf7555,0x795449,0x4b4340,0x796a62,0x957158,0xa7907e,0x615951};
Color ClayTone(Random& rng){return Clay[int(rng.Unit()*std::size(Clay))];}

// A low saddle between taller banks lets a player climb over the sill. Use
// the exact same triangulation for the walk surface and the visible mound.
void Bank(Fabric& f,Random& rng,Vec base,double size,double depth,bool full)
{
    const auto colour=Mix(0x554443,0x835c4a,rng.Unit());
    const double tallSide=rng.Unit()<.5?-1.:1.;
    const double delta=rng.Range(-.21,.21);
    constexpr int Across=16,Along=15;
    Vec grid[Across+1][Along+1];
    for(int i=0;i<=Across;++i)for(int j=0;j<=Along;++j)
    {
        const double u=i*(2./Across)-1.,v=j*(2./Along)-1.;
        const double r=1.-Smooth(.02,1.,std::abs(v-.043*std::sin(4.*u)));
        const double edge=1.-Smooth(.58,1.,std::abs(u));
        const double gate=Smooth(.06,.66,std::abs(u+delta*.44));
        const double h=size*edge*r*(.232+gate*(u*tallSide>0.?.742:.593))*rng.Range(.965,1.035);
        const Vec point{u*2.074,v*depth,h-.032};
        grid[i][j]=base+point;
    }
    auto face=[&](Vec a,Vec b,Vec c){
        f.main.Tri(a,b,c,Tint(colour,rng.Range(.84,1.14)));
        f.solid.Tri(a,b,c,0);
    };
    for(int i=0;i<Across;++i)for(int j=0;j<Along;++j)
    {
        const auto a=grid[i][j],b=grid[i+1][j],c=grid[i+1][j+1],d=grid[i][j+1];
        face(a,b,c);
        face(a,c,d);
    }
    for(int k=0;k<(full?258:87);++k)
    {
        const double x=rng.Range(.12,Across-.12),y=rng.Range(.34,Along-.34);
        const auto i=int(x),j=int(y);
        const Vec pos=grid[i][j]+(grid[i+1][j]-grid[i][j])*(x-i)+(grid[i][j+1]-grid[i][j])*(y-j);
        const double r=rng.Range(.035,.149)*(.89+std::max(0.,pos.z-base.z)*.81);
        const Vec edge=Direction(rng.Unit()*Pi)*r;
        const auto c=ClayTone(rng);
        if(k%3==0) f.main.Stone(pos,{1.52*r,r,r*.88},c,rng,5);
        else f.main.Beam(pos-edge,pos+edge+Up*(r*rng.Range(-.44,.86)),r*1.05,r*.78,c);
    }
    if(!full)return;
    // Fallen lintel, broken timber and steel wire. Keep the middle lane free.
    const Vec a=grid[tallSide>0.?13:3][7]+Up*.015;
    const Vec b=grid[tallSide>0.?13:3][13]+Up*.02;
    f.main.Beam(a,b,.422,.231,Tint(Lintel,.74));
    // The broken lintel sits flush with the bank. Its fine edges affect bullets only.
    for(int j=0;j<3;++j)
    {
        const auto tip=b+North*(j*.14-.15);
        f.main.Tube(tip,tip+East*rng.Range(.2,.63)+Up*rng.Range(.09,.34),.024,Rust,5);
    }
    const auto e=grid[tallSide>0.?3:13][6];
    f.main.Beam(e+Up*.09,e+East*(depth*1.24)-Up*(size*.48),.141,.208,0x453831);
    for(int i=0;i<46;++i)
    {
        const auto p=base+Vec{rng.Range(-2.83,2.83),depth*rng.Range(.7,1.48),.033};
        f.main.Stone(p,{.135,.106,.069},ClayTone(rng),rng,5);
    }
}

void Tear(Fabric& f,Random& rng,Vec edge,double sign,double high,double scale)
{
    const int rows=int(std::ceil(high/.153));
    double length=.06;
    for(int k=0;k<rows;++k)
    {
        const double h=high/rows;
        const double t=(k+.5)/rows;
        length=Clamp(length+rng.Range(-.185,.192),.10,.49);
        // Keep the teeth near body height short enough to clear a helmet
        // on top of a bank. Long overhangs still break up the skyline.
        const double raw=.19+scale*(length+(t>.76?.31:0.)+(t<.17?.16:0.));
        const double reach=edge.z+t*high<3.78?std::min(.416,raw):raw;
        Vec p=edge+Vec{sign*(reach*.5-.062),rng.Range(-.037,.029),t*high};
        const double depth=rng.Range(.395,.532);
        f.main.Box(p,{reach,depth,h+.005},Tint(ClayTone(rng),.85),rng.Range(-.065,.065));
        f.main.Box(p+East*(depth*.5+.004),{reach*.78,.018,h*.78},Tint(ClayTone(rng),.92));
        if(k%2)f.main.Box(p+Vec{-sign*.14,.032,h*.45},{.377,.426,.029},0x59433b);
        if(k%3==1)f.solid.Box(p-North*(sign*.05),{std::max(.09,reach-.085),depth,h*3.},0);
    }
}
void BrokenEdge(Fabric& f,Random& rng,int bay,Tier tier,Row row)
{
    // Joists at an exposed break are the ends of the remaining floor.
    // At the rear, reflect around the same plane as the finished wall.
    const auto begin=f.main.indices.size();
    const double level=tier==Deck?Height:Height*2.;
    const Vec p{bay*Width,row==Street?Spine:Back+Face-BackSpine,level-.113};
    f.main.Box(p,{4.163,.207,.24},0x4f413b);
    for(int i=0;i<11;++i)
    {
        Vec start=p+North*(-1.951+.379*i)+Up*rng.Range(-.07,.044);
        Vec tip=start+Vec{rng.Range(-.085,.085),rng.Range(.213,1.373),rng.Range(-.677,.086)};
        f.main.Beam(start,tip,.167,.159,i%4?0x48382f:0x6c5340);
        if(i%3==1)
        {
            auto end=tip+Vec{rng.Range(-.16,.22),.499,-rng.Range(.217,.798)};
            f.main.Tube(tip,end,.027,Iron,5);
            f.main.Tube(end,end+Vec{-.095,.06,-.352},.024,Tar,5);
        }
    }
    f.main.Attach(begin,Id(bay,tier,Hall));
}
}

static Fabric WingDebris(State damage,Row row)
{
    Fabric result;
    for(int n=-4;n<=4;++n)
    {
        Random rng{(damage.seed*0x98d52c6bu+uint32_t(n+5)*0x7191cdebu)|1u};
        const double x=Width*n;
        const bool base=damage.Gone(n,Lower,row),slab=damage.Gone(n,Deck,row);
        const bool upper=damage.Gone(n,Room,row),roof=damage.Gone(n,Roof,row);
        const bool porch=damage.Gone(n,Balcony,row);
        if(!base && !roof && !porch && !upper && !slab)continue;
        // Full collapses flow into a single continuous surface below.
        // A shallow breach still needs a sill under its intact lintel.
        if(!slab && (base||porch||upper))
        {
            const double size=upper?.94:porch?.77:.58;
            Bank(result,rng,{x,Face+(base?.57:1.25),0.},size,1.98,upper);
        }
        if(upper && !slab)Bank(result,rng,{x,-14.198,Height},.77,1.59,false);
        if(roof && !upper)
        {
            Bank(result,rng,{x,-14.20,Height},.99,1.62,false);
            const auto begin=result.main.indices.size();
            // A cracked parapet and its last courses above the exposed room.
            for(int k=-4;k<=4;++k)
            {
                const double high=.142+rng.Range(.01,.55);
                auto p=Vec{x+k*.443,Face,6.339+high*.5};
                result.main.Box(p,{.455,.47,high},Tint(ClayTone(rng),.84));
                result.solid.Box(p,{.455,.47,high},0);
            }
            result.main.Attach(begin,Id(n,Room,row));
        }
        if(slab && !damage.Gone(n,Deck,Hall))BrokenEdge(result,rng,n,Deck,row);
        if(roof && !damage.Gone(n,Roof,Hall))BrokenEdge(result,rng,n,Roof,row);
        if(base && !slab)
        {
            const auto begin=result.main.indices.size();
            result.main.Box({x,Face,2.611},{Width,.487,.159},0x533f39);
            for(int j=0;j<13;++j)
            {
                const auto p=Vec{x-1.907+.319*j,Face,2.55};
                result.main.Box(p,{.322,.476,rng.Range(.06,.315)},Tint(ClayTone(rng),.91));
            }
            result.main.Attach(begin,Id(n,Deck,row));
        }
        for(int s:{-1,1})
        {
            if(!InBlock(n+s))continue;
            const auto edge=Vec{x+Width*.5*s,Face,0.};
            const auto torn=[&](Tier tier,Vec foot,double rise,double scale){
                const auto begin=result.main.indices.size();
                Tear(result,rng,foot,-s,rise,scale);
                result.main.Attach(begin,Id(n+s,tier,row));
            };
            if(base && !damage.Gone(n+s,Lower,row))torn(Lower,edge,slab?2.92:2.605,slab?.85:.93);
            if(upper && !damage.Gone(n+s,Room,row))torn(Room,edge+Up*3.072,3.281,1.3);
            if(roof && !damage.Gone(n+s,Roof,row))
            {
                const double top=row==Rear?7.45:n+s==3||n+s==4||n+s==-2?6.931:10.0;
                torn(Roof,edge+Up*6.333,top-6.333,1.77);
            }
            for(int h=1;h<=2;++h)
            {
                const Tier level=h==1?Deck:Roof;
                if(!damage.Gone(n,level,row)||damage.Gone(n+s,level,row))continue;
                const auto begin=result.main.indices.size();
                const auto a=edge+Up*(Height*h-.137);
                result.main.Beam(a,a-East*(Face-Spine),.199,.268,0x55433a);
                for(int j=0;j<9;++j)
                {
                    const auto p=a-East*(j*.435);
                    const auto q=p-North*(s*rng.Range(.148,.91))-Up*rng.Range(.04,.527);
                    result.main.Beam(p,q,.164,.112,j%2?Iron:Wood);
                }
                result.main.Attach(begin,Id(n+s,level,row));
            }
        }
    }
    // The courtyard's outer wall is reversed. Mirror normals and winding
    // together so it receives light and blocks shots from either side.
    if(row==Rear)for(auto* sheet:{&result.main,&result.solid})
    {
        for(auto& v:sheet->vertices)
        {
            v.y=float(Back+Face-v.y);
            v.ny=-v.ny;
        }
        for(size_t i=0;i<sheet->indices.size();i+=3)std::swap(sheet->indices[i+1],sheet->indices[i+2]);
    }
    return result;
}

Fabric Debris(House house,State damage)
{
    auto result=WingDebris(damage,Street);
    const auto rear=WingDebris(damage,Rear);
    result.main.Append(rear.main,{});
    result.solid.Append(rear.solid,{});
    for(int n=-4;n<=4;++n)
    {
        const bool deck=damage.Gone(n,Deck,Hall);
        const bool top=damage.Gone(n,Roof,Hall);
        if(!top && !deck && !damage.Gone(n,Lower,Hall))continue;
        Random rng{(damage.seed+uint32_t(n+8)*0xd491323bu)|1u};
        // Maintain a shallow traverse across the centre passage on either floor.
        if(!deck)Bank(result,rng,{Width*n,Center(Hall),top?Height:0.},.49,1.11,false);
        for(int j=0;j<2;++j)if(j?top:deck)
        {
            for(int sign:{-1,1})
            {
                const double z=Height*(j+1)-.14;
                const double x=Width*(n+sign*.5);
                const Tier level=j?Roof:Deck;
                if(InBlock(n+sign) && !damage.Gone(n+sign,level,Hall))
                {
                    const auto begin=result.main.indices.size();
                    result.main.Beam({x,BackSpine,z},{x,Spine,z},.135,.22,0x594c43);
                    result.main.Attach(begin,Id(n+sign,level,Hall));
                }
                const double y=sign>0?Spine:BackSpine;
                const auto wing=sign>0?Street:Rear;
                if(!damage.Gone(n,level,wing))
                {
                    const auto begin=result.main.indices.size();
                    result.main.Beam({Width*n-2.08,y,z},{Width*n+2.08,y,z},.144,.22,0x574a45);
                    result.main.Attach(begin,Id(n,level,wing));
                }
            }
        }
    }
    FallenMasonry(result,house,damage);
    if(house==East16)
    {
        for(auto* sheet:{&result.main,&result.solid,&result.glow})
            for(auto& v:sheet->vertices)
            {
                v.x=-v.x;v.y=-v.y;
                v.nx=-v.nx;v.ny=-v.ny;
            }
    }
    return result;
}
}
