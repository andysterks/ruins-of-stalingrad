#include "Combat/Surface.h"
#include <algorithm>

namespace Arsenal
{
void FSurface::Build(const Volga::Mesh& geometry)
{
    Layers.Reset();
    SharedPanels=0;
    Panels.Reset();
    Cells.Reset();
    Panels.Reserve(int32(geometry.indices.size()/3));
    const auto point=[&](size_t i)
    {
        const auto& v=geometry.vertices[geometry.indices[i]];
        return FVector3f(v.x,v.y,v.z);
    };
    for(size_t i=0;i<geometry.indices.size();i+=3)
    {
        const FVector3f a=point(i),u=point(i+1)-a,v=point(i+2)-a;
        if((u^v).SizeSquared()>1.e-15f)
            Panels.Add({a,u,v,geometry.vertices[geometry.indices[i]].color});
    }
    if(Panels.Num()) Partition(0,Panels.Num());
}
void FSurface::Include(const TSharedPtr<const FSurface>& layer)
{
    if(!layer || layer.Get()==this)return;
    if(!layer->Cells.IsEmpty())Layers.Add(layer);
    Layers.Append(layer->Layers);
    SharedPanels+=layer->Count();
}
int32 FSurface::Partition(int32 begin,int32 end)
{
    FVector3f lo=Panels[begin].A,hi=lo;
    for(int32 j=begin;j<end;++j)
    {
        const auto& p=Panels[j];
        lo=lo.ComponentMin(p.A).ComponentMin(p.A+p.U).ComponentMin(p.A+p.V);
        hi=hi.ComponentMax(p.A).ComponentMax(p.A+p.U).ComponentMax(p.A+p.V);
    }
    const int32 index=Cells.Add({lo-FVector3f(.0001f),hi+FVector3f(.0001f),begin,end-begin});
    if(end-begin>8)
    {
        const FVector3f size=hi-lo;
        int axis=size.Y>size.X?1:0;
        if(size.Z>size[axis]) axis=2;
        const auto key=[axis](const FPanel& p){return p.A[axis]*3.f+p.U[axis]+p.V[axis];};
        const int32 middle=(begin+end)/2;
        auto* data=Panels.GetData();
        std::nth_element(data+begin,data+middle,data+end,[&](const auto& a,const auto& b){return key(a)<key(b);});
        // Left is the next node. First stores the right child in a branch.
        Partition(begin,middle);
        const int32 right=Partition(middle,end);
        Cells[index].First=right;
        Cells[index].Count=0;
    }
    return index;
}
bool FSurface::Visit(int32 cell,FVector3f start,FVector3f dir,FVector3f inverse,FContact& hit) const
{
    const FNode& n=Cells[cell];
    const FVector3f a=(n.Low-start)*inverse,b=(n.High-start)*inverse;
    if(FMath::Max(0.f,a.ComponentMin(b).GetMax())>FMath::Min(float(hit.Distance),a.ComponentMax(b).GetMin())) return false;
    if(n.Count==0)
    {
        const bool left=Visit(cell+1,start,dir,inverse,hit);
        return Visit(n.First,start,dir,inverse,hit) || left;
    }
    bool found=false;
    for(int32 j=n.First;j<n.First+n.Count;++j)
    {
        const FPanel& face=Panels[j];
        const FVector3f cross=dir^face.V;
        const float det=face.U|cross;
        if(FMath::Abs(det)<1.e-10f) continue;
        const FVector3f offset=start-face.A;
        const float u=(offset|cross)/det;
        if(u<-.000002f || u>1.000002f) continue;
        const FVector3f side=offset^face.U;
        const float v=(dir|side)/det;
        if(v<-.000002f || u+v>1.000002f) continue;
        const float along=(face.V|side)/det;
        if(along<.0001f || along>=hit.Distance) continue;
        found=true;
        hit.Distance=along;
        hit.Normal=FVector(face.U^face.V).GetSafeNormal(1.e-22)*(det<0.f?-1.:1.);
        hit.Colour=face.Colour;
    }
    return found;
}
bool FSurface::Trace(FVector start,FVector direction,FContact& hit) const
{
    if(hit.Distance<=0.)return false;
    const auto reciprocal=[](double x){return FMath::Abs(x)<1.e-12?1.e15f:float(1./x);};
    const FVector3f origin(start),dir(direction),inv(reciprocal(direction.X),reciprocal(direction.Y),reciprocal(direction.Z));
    bool found=!Cells.IsEmpty() && Visit(0,origin,dir,inv,hit);
    for(const auto& layer:Layers)found=layer->Visit(0,origin,dir,inv,hit)||found;
    return found;
}
bool FSurface::Clear(FVector a,FVector b,double margin) const
{
    FContact hit{(b-a).Size()-margin};
    return !Trace(a,(b-a).GetSafeNormal(),hit);
}

void FSurface::Nearest(int32 cell,FVector3f p,float& limitSquared,FVector3f& closest) const
{
    const FNode& n=Cells[cell];
    if((p-p.ComponentMax(n.Low).ComponentMin(n.High)).SizeSquared()>=limitSquared) return;
    if(!n.Count)
    {
        Nearest(cell+1,p,limitSquared,closest);
        Nearest(n.First,p,limitSquared,closest);
        return;
    }
    for(int32 i=n.First;i<n.First+n.Count;++i)
    {
        const auto& f=Panels[i];
        const FVector3f q(FMath::ClosestPointOnTriangleToPoint(FVector(p),FVector(f.A),FVector(f.A+f.U),FVector(f.A+f.V)));
        const float d=(p-q).SizeSquared();
        if(d<limitSquared) { limitSquared=d;closest=q; }
    }
}
bool FSurface::PushOut(FVector& p,double radius,FVector& normal) const
{
    if(Cells.IsEmpty() && Layers.IsEmpty())return false;
    FVector3f closest=FVector3f::ZeroVector;
    const float square=float(radius*radius);
    float distance=square;
    const FVector3f point(p);
    if(!Cells.IsEmpty())Nearest(0,point,distance,closest);
    for(const auto& layer:Layers)layer->Nearest(0,point,distance,closest);
    if(distance>=square) return false;
    normal=(p-FVector(closest)).GetSafeNormal(1.e-15,FVector::UpVector);
    p=FVector(closest)+normal*radius;
    return true;
}
}
