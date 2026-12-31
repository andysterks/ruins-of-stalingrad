#include "Play/Arena.h"

namespace Volga::Play
{
void SightLines::Build(const Mesh& model)
{
    layers.clear();
    faces.clear();
    nodes.clear();
    faces.reserve(model.indices.size()/3);
    nodes.reserve(model.indices.size()/8);
    size_t span=0;
    for(size_t i=0;i<model.indices.size();i+=3)
    {
        const auto& v=model.vertices[model.indices[i]];
        Vec a=v.Point(),u=model.vertices[model.indices[i+1]].Point()-a,b=model.vertices[model.indices[i+2]].Point()-a;
        if(Cross(u,b).Sq()<1.e-19) continue;
        while(span<model.anchors.size() && i>=model.anchors[span].end)++span;
        const int owner=span<model.anchors.size() && i>=model.anchors[span].begin?model.anchors[span].part:-1;
        faces.push_back({Point::Pack(a),Point::Pack(u),Point::Pack(b),v.color&0xffffffu,uint8_t(owner+1)});
    }
    if(!faces.empty()) Divide(0,int(faces.size()));
}
int SightLines::Divide(int left,int right)
{
    Vec lo{1.e9,1.e9,1.e9},hi=-lo;
    const auto expand=[&](Vec p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    };
    for(int j=left;j<right;++j)
    {
        const auto& t=faces[j];
        const auto a=t.a.Read();
        expand(a);expand(a+t.b.Read());expand(a+t.c.Read());
    }
    const int n=int(nodes.size());
    constexpr Vec epsilon{.00001,.00001,.00001};
    nodes.push_back({Point::Pack(lo-epsilon),Point::Pack(hi+epsilon),left,right-left});
    if(right-left<=8) return n;
    const Vec span=hi-lo;
    const int axis=span.z>std::max(span.x,span.y)?2:span.x>span.y?0:1;
    const auto key=[&](const Triangle& t){return t.a.Component(axis)*3.f+t.b.Component(axis)+t.c.Component(axis);};
    const int middle=(left+right)/2;
    std::nth_element(faces.begin()+left,faces.begin()+middle,faces.begin()+right,
        [&](const auto& a,const auto& b){return key(a)<key(b);});
    Divide(left,middle);
    const int second=Divide(middle,right);
    nodes[n].first=second;
    nodes[n].count=-axis;
    return n;
}
bool SightLines::Visit(int index,Vec o,Vec d,Vec inv,Impact& hit) const
{
    const auto& n=nodes[index];
    const Vec a=n.lo.Read()-o,b=n.hi.Read()-o;
    auto range=[&](double l,double h,double i,double& enter,double& leave){
        const double nearT=l*i,farT=h*i;
        enter=std::max(enter,std::min(nearT,farT));
        leave=std::min(leave,std::max(nearT,farT));
    };
    double enter=0.,leave=hit.range;
    range(a.x,b.x,inv.x,enter,leave);
    range(a.y,b.y,inv.y,enter,leave);
    range(a.z,b.z,inv.z,enter,leave);
    if(enter>leave) return false;
    if(n.count<=0)
    {
        const bool reverse=(n.count==0?d.x:n.count==-1?d.y:d.z)<0.;
        const bool first=Visit(reverse?n.first:index+1,o,d,inv,hit);
        return Visit(reverse?index+1:n.first,o,d,inv,hit)||first;
    }
    bool result=false;
    for(int j=n.first;j<n.first+n.count;++j)
    {
        const auto& face=faces[j];
        const auto u=face.b.Read(),v=face.c.Read(),w=Cross(d,v);
        const double det=u.Dot(w);
        if(std::abs(det)<1.e-12) continue;
        const auto delta=o-face.a.Read();
        const double x=delta.Dot(w)/det;
        if(x<-.000001||x>1.000001) continue;
        const auto perp=Cross(delta,u);
        const double y=d.Dot(perp)/det;
        if(y<-.000001||x+y>1.000001) continue;
        const double t=v.Dot(perp)/det;
        if(t<.0001||t>=hit.range) continue;
        hit={t,Unit(Cross(u,v))*(det<0.?-1.:1.),face.color,int(face.anchor)-1};
        result=true;
    }
    return result;
}
void SightLines::Include(std::shared_ptr<const SightLines> layer)
{
    if(!layer || layer.get()==this)return;
    if(!layer->nodes.empty())layers.push_back(layer);
    layers.insert(layers.end(),layer->layers.begin(),layer->layers.end());
}
bool SightLines::Ray(Vec origin,Vec direction,Impact& hit) const
{
    if(hit.range<=0.)return false;
    auto r=[](double x){return std::abs(x)<1.e-15?1.e17:1./x;};
    const Vec inverse{r(direction.x),r(direction.y),r(direction.z)};
    bool found=!nodes.empty() && Visit(0,origin,direction,inverse,hit);
    for(const auto& layer:layers)found=layer->Visit(0,origin,direction,inverse,hit)||found;
    return found;
}
size_t SightLines::Cost() const
{
    size_t cost=faces.capacity()*sizeof(Triangle)+nodes.capacity()*sizeof(Leaf)+layers.capacity()*sizeof(layers[0]);
    for(const auto& layer:layers)cost+=layer->faces.capacity()*sizeof(Triangle)+layer->nodes.capacity()*sizeof(Leaf);
    return cost;
}
}
