#include "Art/Fracture.h"

namespace Volga::Breakage
{
namespace
{
struct Polygon
{
    Vertex v[16]{};
    int n=0;
    // Split the actual triangles, retaining the artist's planar texture,
    // winding and normal. This includes the former one-piece upstairs slab.
    Polygon Slice(Vec axis,double plane)
    {
        Polygon a,b;
        if(n==0)return a;
        auto prev=v[n-1];
        double d=prev.Point().Dot(axis)-plane;
        for(int i=0;i<n;++i)
        {
            const auto& cur=v[i];
            const double e=cur.Point().Dot(axis)-plane;
            if((e<0.)!=(d<0.))
            {
                const double t=d/(d-e);
                auto q=prev;
                const auto p=prev.Point()+(cur.Point()-prev.Point())*t;
                q.x=float(p.x);q.y=float(p.y);q.z=float(p.z);
                q.u=float(prev.u+(cur.u-prev.u)*t);
                q.v=float(prev.v+(cur.v-prev.v)*t);
                a.v[a.n++]=q;
                b.v[b.n++]=q;
            }
            auto& side=e<0.?a:b;
            side.v[side.n++]=cur;
            d=e;
            prev=cur;
        }
        *this=b;
        return a;
    }
    void Write(Mesh& dst) const
    {
        if(n<3)return;
        const int start=int(dst.vertices.size());
        dst.vertices.insert(dst.vertices.end(),v,v+n);
        for(int i=2;i<n;++i)
        {
            if(Cross(v[i-1].Point()-v[0].Point(),v[i].Point()-v[0].Point()).Sq()>1.e-19)
                dst.Face(start,start+i-1,start+i);
        }
    }
};
Polygon FaceOf(const Mesh& m,size_t index)
{
    return {{m.vertices[m.indices[index]],m.vertices[m.indices[index+1]],m.vertices[m.indices[index+2]]},3};
}

void Process(const Works& w,Mesh& sheet,Mesh Fabric::*layer,size_t Works::Span::*key,Structure& shell)
{
    Mesh fixed;
    auto inside=[&](size_t i,const std::array<Works::Span,2>& range){
        return i>=range[0].*key && i<range[1].*key;
    };
    // Reuse indices for the rest of the city, split only the west house.
    fixed.vertices=sheet.vertices;
    fixed.indices.reserve(sheet.indices.size());
    for(size_t i=0;i<sheet.indices.size();i+=3)
    {
        if(inside(i,w.laundry))
        {
            FaceOf(sheet,i).Write(shell.part[Id(-3,Room)].*layer);
            continue;
        }
        if(!inside(i,w.westShell) && !inside(i,w.westDressing))
        {
            fixed.Face(sheet.indices[i],sheet.indices[i+1],sheet.indices[i+2]);
            continue;
        }
        auto polygon=FaceOf(sheet,i);
        const bool roofTip=std::min({polygon.v[0].z,polygon.v[1].z,polygon.v[2].z})>6.61f;
        polygon.Slice(East,roofTip?-17.41:Spine).Write(fixed);
        if(!polygon.n)continue;
        // Keep a thin strip of the outside return wall attached to the gable.
        polygon.Slice(North,-18.43).Write(fixed);
        auto inner=polygon.Slice(North,18.43);
        polygon.Write(fixed);
        for(int n=-4;n<=4 && inner.n;++n)
        {
            auto bay=inner.Slice(North,Width*(n+.5));
            if(!bay.n)continue;
            const auto store=[&](Tier t,const Polygon& face){face.Write(shell.part[Id(n,t)].*layer);};
            store(Lower,bay.Slice(Up,2.577));
            if(HasPorch(n))
            {
                store(Deck,bay.Slice(Up,3.072));
                auto story=bay.Slice(Up,4.485);
                auto wall=story.Slice(East,-12.024);
                store(Balcony,story);
                store(Deck,wall.Slice(Up,3.338));
                store(Room,wall);
            }
            else store(Deck,bay.Slice(Up,3.338));
            store(Room,bay.Slice(Up,6.346));
            store(Roof,bay);
        }
    }
    sheet=std::move(fixed);
}
}
void Structure::Split(Works& w)
{
    Process(w,w.main,&Fabric::main,&Works::Span::main,*this);
    Process(w,w.solid,&Fabric::solid,&Works::Span::solid,*this);
    Process(w,w.glow,&Fabric::glow,&Works::Span::glow,*this);
}
void Fabric::AppendTo(Works& out) const
{
    out.main.Append(main,{});
    out.solid.Append(solid,{});
    out.glow.Append(glow,{});
}
void Structure::Assemble(Works& w,State state,const Fabric& scar) const
{
    for(int id=0;id<Amount;++id)
        if(!(state.lost&Bit(id)))part[id].AppendTo(w);
    scar.AppendTo(w);
}
std::vector<Shard> Structure::Fragments(const Failure& f) const
{
    std::vector<Shard> out;
    Random dice{(f.end.seed*0x9e3779b1u+f.end.count*3728971u)|1u};
    for(int id=0;id<Amount;++id)
    {
        if(!(f.changed&Bit(id)))continue;
        const auto& m=part[id].main;
        const bool cap=Level(id)==Roof;
        const bool thin=Level(id)==Deck || Level(id)==Balcony;
        const double height=cap?8.47:thin?3.02:Level(id)==Room?4.95:1.42;
        const Vec anchor{Bay(id)*Width,Face,height};
        const Vec axis{1.,dice.Range(-.21,.21),dice.Range(-.41,.41)};
        const Vec cross=thin?Vec{.15,1.,-.37}:Vec{dice.Range(-.46,.46),dice.Range(-.26,.26),1.};
        const double limit=cross.Dot(anchor)+(thin?-.61:dice.Range(-.32,.32));
        const double plane=axis.Dot(anchor)+dice.Range(-.36,.36);
        std::array<Mesh,6> pieces;
        for(size_t i=0;i<m.indices.size();i+=3)
        {
            auto face=FaceOf(m,i);
            for(int j=0;j<3 && face.n;++j)
            {
                auto chip=j<2?face.Slice(axis,plane+(j?1.09:-.69)):face;
                chip.Slice(cross,limit).Write(pieces[j*2]);
                chip.Write(pieces[j*2+1]);
            }
        }
        for(auto& mesh:pieces)
        {
            if(mesh.indices.empty())continue;
            // Drop the laundry when its anchor is lost. Calculate the shard's
            // bounds from the remaining triangles so a wire across the tram
            // line cannot move the pivot out into the middle of the street.
            if(id==Id(-3,Room))
            {
                std::vector<int> triangles;
                for(size_t k=0;k<mesh.indices.size();k+=3)
                {
                    bool wire=false;
                    for(size_t j=k;j<k+3;++j)wire|=mesh.vertices[mesh.indices[j]].y> -10.2;
                    if(!wire)triangles.insert(triangles.end(),mesh.indices.begin()+k,mesh.indices.begin()+k+3);
                }
                mesh.indices=std::move(triangles);
                if(mesh.indices.empty())continue;
            }
            Vec lo{100.,100.,100.},hi=-lo;
            for(auto index:mesh.indices)
            {
                auto p=mesh.vertices[index].Point();
                lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
            }
            const auto pivot=(lo+hi)*.5;
            out.push_back({id,pivot,(hi-lo)*.5,std::move(mesh)});
        }
    }
    return out;
}
}
