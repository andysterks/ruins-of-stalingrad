#include "Art/Rain.h"
#include "Art/Works.h"

namespace Volga
{
Vec Catchment::Grid(Vec p)
{
    const Vec q=p+Wind*p.z;
    return {(q.x+25.)/Cell-.5,(q.y+36.)/Cell-.5,p.z};
}

void Catchment::Project(const Mesh& scene)
{
    surface.assign(Width*Depth,0.f);
    for(size_t i=0;i<scene.indices.size();i+=3)
    {
        const auto pt=[&](size_t k){return Grid(scene.vertices[scene.indices[i+k]].Point());};
        const Vec a=pt(0),b=pt(1),c=pt(2);
        if(std::max({a.z,b.z,c.z})<.02) continue;
        const Vec u=b-a,v=c-a;
        const double den=u.x*v.y-u.y*v.x;
        if(std::abs(den)<.00001) continue;
        const int left=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x}))));
        const int right=std::min(Width-1,int(std::floor(std::max({a.x,b.x,c.x}))));
        const int top=std::max(0,int(std::ceil(std::min({a.y,b.y,c.y}))));
        const int bottom=std::min(Depth-1,int(std::floor(std::max({a.y,b.y,c.y}))));
        for(int y=top;y<=bottom;++y) for(int x=left;x<=right;++x)
        {
            const double s=((x-a.x)*v.y-(y-a.y)*v.x)/den;
            const double t=((y-a.y)*u.x-(x-a.x)*u.y)/den;
            if(s<-.00001 || t<-.00001 || s+t>1.00001) continue;
            auto& height=surface[y*Width+x];
            height=std::max(height,float(a.z+s*u.z+t*v.z));
        }
    }
}

double Catchment::Height(int x,int y) const
{
    if(surface.empty() || x<0 || y<0 || x>=Width || y>=Depth) return 0.;
    return surface[y*Width+x];
}

double Catchment::Exposure(Vec position) const
{
    if(position.z<0.) return 0.;
    const Vec at=Grid(position);
    int exposed=0;
    for(int i=-4;i<=4;i+=2) for(int j=-4;j<=4;j+=2)
        if(Height(int(at.x+.5)+i,int(at.y+.5)+j)<position.z+.1) ++exposed;
    return exposed/25.;
}

Mesh Catchment::MakeDrizzle() const
{
    Mesh rain;
    Random r{98723};
    // Sample a fraction of the possible trajectories, once at load time.
    // The material moves each strip along its own length using absolute time.
    for(int y=0;y<Depth;y++) for(int x=0;x<Width;x++)
    {
        if(r.Unit()>.147) continue;
        const double base=Height(x,y)+.043;
        const double span=r.Range(13.7,17.2)-base;
        if(span<1.) continue;
        const double phase=r.Unit();
        const Vec axis=Up-Wind;
        const Vec mid=Vec{(x+.5)*Cell-25.,(y+.5)*Cell-36.,0.}+axis*(base+span*.5);
        const Vec width=Direction(r.Unit()*Pi)*r.Range(.004,.0092);
        const Vec h=axis*r.Range(.065,.175);
        const Color color=Mix(0x560000,0x770000,r.Unit());
        const Vec n=Unit(Cross(width,h));
        const int start=rain.Add(mid-width,n,color,phase,span);
        rain.Add(mid+width,n,color,phase,span);
        rain.Add(mid+width*.38+h,n,0x100000,phase,span);
        rain.Add(mid-width*.38+h,n,0x100000,phase,span);
        rain.Face(start,start+1,start+2);
        rain.Face(start,start+2,start+3);
    }
    return rain;
}
}
