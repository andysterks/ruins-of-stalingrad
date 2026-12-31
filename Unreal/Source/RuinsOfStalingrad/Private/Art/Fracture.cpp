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
        // Pick the broader diagonal of clipped quads. Sliver triangles along
        // cornices otherwise turn an edge hit into a miss after float packing.
        int first=0;
        if(n==4)
        {
            const auto area=[&](int i){
                const auto p=v[i].Point();
                return Cross(v[(i+1)%4].Point()-p,v[(i+2)%4].Point()-p).Sq();
            };
            const auto a=area(0),b=area(1),c=area(2),d=area(3);
            // On trapezoids both diagonals may share the same smallest
            // area. Keep the broad face on the full, uncut source edge.
            if(std::min(b,d)>std::min(a,c) || (std::min(b,d)==std::min(a,c) && b>a))
                first=1;
        }
        const int start=int(dst.vertices.size());
        dst.vertices.insert(dst.vertices.end(),v,v+n);
        for(int i=2;i<n;++i)
        {
            const int b=first+i-1,c=(first+i)%n;
            if(Cross(v[b].Point()-v[first].Point(),v[c].Point()-v[first].Point()).Sq()>1.e-19)
                dst.Face(start+first,start+b,start+c);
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
    // Geometry spans from StreetCar include every small attachment.
    size_t prop=0,fixture=0,panel=0;
    fixed.vertices=sheet.vertices;
    fixed.indices.reserve(sheet.indices.size());
    for(size_t i=0;i<sheet.indices.size();i+=3)
    {
        // Sorted, non-overlapping spans. A crate and its collision hull
        // must disappear together if the roadway below is torn out.
        while(prop<w.roadside.size() && i>=w.roadside[prop][1].*key)++prop;
        if(prop<w.roadside.size() && inside(i,w.roadside[prop]))
        {FaceOf(sheet,i).Write(shell.props[prop].*layer);continue;}
        while(panel<w.carriage.size() && i>=w.carriage[panel].geometry[1].*key)++panel;
        if(panel<w.carriage.size() && inside(i,w.carriage[panel].geometry))
        {
            FaceOf(sheet,i).Write(shell.wagon[w.carriage[panel].id].*layer);
            continue;
        }
        if(inside(i,w.pavement)){FaceOf(sheet,i).Write(shell.road.*layer);continue;}
        if(inside(i,w.chips)||inside(i,w.runoff)||inside(i,w.litter[0])||inside(i,w.litter[1])||inside(i,w.litter[2]))
        {FaceOf(sheet,i).Write(shell.grit.*layer);continue;}
        if(inside(i,w.rails)){FaceOf(sheet,i).Write(shell.track.*layer);continue;}
        if(inside(i,w.laundry))
        {
            FaceOf(sheet,i).Write(shell.line.*layer);
            continue;
        }
        const auto belongs=[&](House h){
            return inside(i,w.flats[h].shell) || inside(i,w.flats[h].dressing);
        };
        const auto h=belongs(West17)?West17:East16;
        if(h==East16 && !belongs(East16))
        {
            fixed.Face(sheet.indices[i],sheet.indices[i+1],sheet.indices[i+2]);
            continue;
        }
        // A pendant crosses the geometric slice between the storeys.
        // Its cable, shade, emissive bulb and light share one ceiling.
        while(fixture<w.pendants.size() && i>=w.pendants[fixture].geometry[1].*key)++fixture;
        if(fixture<w.pendants.size() && inside(i,w.pendants[fixture].geometry))
        {
            const auto support=w.lights[w.pendants[fixture].light].support;
            if(support>=0)
            {
                FaceOf(sheet,i).Write(shell.part[support].*layer);
                continue;
            }
        }
        if(inside(i,w.flats[h].stairs[0]) || inside(i,w.flats[h].stairs[1]))
        {
            // The landing and its flight are borne by the rear end bay.
            // The authored left/right axis is reversed in house space.
            const int n=inside(i,w.flats[h].stairs[0])?RadiusInBays:-RadiusInBays;
            const int id=Id(n,Deck,Rear);
            auto& section=shell.part[Piece(h,id)].*layer;
            const size_t first=section.indices.size();
            FaceOf(sheet,i).Write(section);
            section.Attach(first,id);
            continue;
        }
        auto polygon=FaceOf(sheet,i);
        auto cut=[&](Polygon strip,Row row){
            if(!strip.n)return;
            // Let the end bays take their gable with them. Split both
            // visible triangles and swept collision at identical boundaries.
            for(int n=-4;n<=4 && strip.n;++n)
            {
                auto bay=n==4?strip:strip.Slice(Orient(h,North),Width*(n+.5));
                if(!bay.n)continue;
                const auto store=[&](Tier t,const Polygon& face){face.Write(shell.part[Piece(h,Id(n,t,row))].*layer);};
                store(Lower,bay.Slice(Up,2.577));
                if(row==Street && HasPorch(n))
                {
                    store(Deck,bay.Slice(Up,3.072));
                    auto story=bay.Slice(Up,4.485);
                    auto wall=story.Slice(Orient(h,East),-12.024);
                    store(Balcony,story);
                    store(Deck,wall.Slice(Up,3.338));
                    store(Room,wall);
                }
                else store(Deck,bay.Slice(Up,3.338));
                store(Room,bay.Slice(Up,6.346));
                store(Roof,bay);
            }
        };
        const bool roofTip=std::min({polygon.v[0].z,polygon.v[1].z,polygon.v[2].z})>6.61f;
        cut(polygon.Slice(Orient(h,East),BackSpine),Rear);
        cut(polygon.Slice(Orient(h,East),roofTip?-17.41:Spine),Hall);
        cut(polygon,Street);
    }
    sheet=std::move(fixed);
}
}
void Structure::Split(Works& w)
{
    for(const auto& hanger:w.pendants)
    {
        auto& lamp=w.lights[hanger.light];
        const auto h=SideOf(lamp.at);
        if(!OnBuilding(h,lamp.at))continue;
        const auto p=Orient(h,lamp.at);
        lamp.support=Piece(h,Id(Nearest(p.x),p.z<Height?Deck:Roof,RowAt(p.y)));
    }
    props.resize(w.roadside.size());
    Process(w,w.main,&Fabric::main,&Works::Span::main,*this);
    Process(w,w.solid,&Fabric::solid,&Works::Span::solid,*this);
    Process(w,w.glow,&Fabric::glow,&Works::Span::glow,*this);
    for(int i=0;i<Tram::Count;++i)wagon[i].main.Attach(0,Amount+i);
}
void Fabric::AppendTo(Works& out) const
{
    out.main.Append(main,{});
    out.solid.Append(solid,{});
    out.glow.Append(glow,{});
}
void Structure::Assemble(Works& w,const Houses& walls,const Houses& ground,
    std::span<const Crater> holes,Mesh* surface,Tram::Mask tram) const
{
    auto paving=Pavement(holes);
    paving.AppendTo(w);
    if(surface)*surface=std::move(paving.main);
    Standing(walls,tram,[&](const Fabric& intact){intact.AppendTo(w);});
    if(tram)Wreck(tram,holes).AppendTo(w);
    for(auto h:Both)
    {
        if(ground[h].lost.any())Debris(h,ground[h]).AppendTo(w);
    }
}
std::vector<Shard> Structure::Fragments(const Failure& f) const
{
    std::vector<Shard> out;
    Random dice{(f.end.seed*0x9e3779b1u+f.end.count*3728971u)|1u};
    for(int id=0;id<Amount+Tram::Count;++id)
    {
        const bool metal=id>=Amount;
        if(metal?!Tram::Gone(f.carriage.added,id-Amount):!f.changed[id])continue;
        const auto h=f.strike.side;
        const auto& m=metal?wagon[id-Amount].main:part[Piece(h,id)].main;
        const bool cap=!metal && Level(id)==Roof;
        const bool thin=metal?((id-Amount)%4==Tram::Bed || (id-Amount)%4==Tram::Lid):Level(id)==Deck || Level(id)==Balcony;
        const double height=cap?8.47:thin?3.02:Level(id)==Room?4.95:1.42;
        const Vec anchor=metal?Tram::Pivot(id-Amount):Orient(h,{Bay(id)*Width,Center(RowOf(id)),height});
        const Vec axis=metal?Direction(Tram::Angle+.28,.26):Orient(h,{1.,dice.Range(-.21,.21),dice.Range(-.41,.41)});
        const Vec cross=Orient(h,thin?Vec{.15,1.,-.37}:Vec{dice.Range(-.46,.46),dice.Range(-.26,.26),1.});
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
