#include "Play/Arena.h"

namespace Volga::Play
{
void Paving::Strip::Add(double bottom,double top)
{
    int16_t lo=int16_t(std::floor(bottom*100.+.0001)),hi=int16_t(std::ceil(top*100.-.0001));
    if(hi<lo) hi=lo;
    int i=0;
    while(i<count && spans[i].top<lo-1) ++i;
    int j=i;
    while(j<count && spans[j].bottom<=hi+1)
    {
        lo=std::min(spans[j].bottom,lo);
        hi=std::max(spans[j].top,hi);
        ++j;
    }
    if(i==j)
    {
        if(count==8)
        {
            // If many layers of trim coincide at a post, conservatively
            // close the thinnest gap. Navigation must never open a hole.
            int best=0;
            for(int k=1;k<7;++k)
                if(spans[k+1].bottom-spans[k].top<spans[best+1].bottom-spans[best].top) best=k;
            spans[best].top=spans[best+1].top;
            for(int k=best+1;k<7;++k) spans[k]=spans[k+1];
            --count;
            Add(bottom,top);
            return;
        }
        for(int k=count;k>i;--k) spans[k]=spans[k-1];
        ++count;
    }
    else
    {
        for(int k=j;k<count;++k) spans[i+1+k-j]=spans[k];
        count=int16_t(count+1-j+i);
    }
    spans[i]={lo,hi};
}
namespace
{
struct Rim
{
    Vec corners[12];
    int count=0;
    void Clip(const Rim& from,double bound,int axis,bool below)
    {
        count=0;
        if(!from.count) return;
        Vec a=from.corners[from.count-1];
        const auto distance=[&](Vec v){return ((axis?v.y:v.x)-bound)*(below?-1.:1.);};
        double da=distance(a);
        for(int j=0;j<from.count;++j)
        {
            const Vec b=from.corners[j];
            const double db=distance(b);
            if((db<0.)!=(da<0.)) corners[count++]=a+(b-a)*(da/(da-db));
            if(db>=0.) corners[count++]=b;
            da=db;
            a=b;
        }
    }
};
}
void Paving::Paint(Vec a,Vec b,Vec c,bool bank)
{
    const int low=std::max(0,int(std::floor((std::min({a.y,b.y,c.y})-origin.y)/UnitSize)));
    const int high=std::min(height-1,int(std::floor((std::max({a.y,b.y,c.y})-origin.y)/UnitSize)));
    const Rim face{{a,b,c},3};
    Rim temp,step,bounds;
    for(int y=low;y<=high;++y)
    {
        const double startY=origin.y+y*UnitSize;
        temp.Clip(face,startY,1,false);
        step.Clip(temp,startY+UnitSize,1,true);
        if(!step.count) continue;
        double left=step.corners[0].x,right=left;
        for(int i=1;i<step.count;++i)
        {
            left=std::min(left,step.corners[i].x);
            right=std::max(right,step.corners[i].x);
        }
        const int x0=std::max(0,int(std::floor((left-origin.x)/UnitSize)));
        const int x1=std::min(width-1,int(std::floor((right-origin.x)/UnitSize)));
        const bool flat=a.z==b.z && b.z==c.z;
        for(int x=x0;x<=x1;++x)
        {
            auto& column=grid[y*width+x];
            if(flat){column.Add(bank?std::min(a.z,-.06):a.z,a.z);continue;}
            double startX=origin.x+x*UnitSize;
            temp.Clip(step,startX,0,false);
            bounds.Clip(temp,startX+UnitSize,0,true);
            if(!bounds.count) continue;
            double z0=bounds.corners[0].z,z1=z0;
            for(int i=1;i<bounds.count;++i)
            {
                z0=std::min(z0,bounds.corners[i].z);
                z1=std::max(z1,bounds.corners[i].z);
            }
            column.Add(bank?std::min(z0,-.06):z0,z1);
        }
    }
}
void Paving::Build(const Mesh& solid,const District& site)
{
    origin={site.west,-site.depth,0.};
    width=int(std::ceil((site.east-site.west)/UnitSize));
    height=int(std::ceil(2.*site.depth/UnitSize));
    grid.assign(size_t(width)*height,Strip{});
    for(size_t i=0;i<solid.indices.size();i+=3)
    {
        const auto pt=[&](size_t j){return solid.vertices[solid.indices[i+j]].Point();};
        Paint(pt(0),pt(1),pt(2),solid.vertices[solid.indices[i]].color==FillToGrade);
    }
}
Clearance Paving::Room(Vec p,double step,double radius) const
{
    auto q=p-origin;
    if(q.x<radius||q.y<radius||q.x>=width*UnitSize-radius||q.y>=height*UnitSize-radius)
        return {128.,-48.};
    const int x0=int((q.x-radius)/UnitSize),x1=int((q.x+radius)/UnitSize);
    const int y0=int((q.y-radius)/UnitSize),y1=int((q.y+radius)/UnitSize);
    const int floorCap=int(std::floor((p.z+step)*100.+.01));
    int lo=-4800,hi=12800;
    for(int y=y0;y<=y1;++y)
    {
        const double dy=std::max(0.,std::abs(q.y-(y+.5)*UnitSize)-.5*UnitSize);
        const auto* row=grid.data()+y*width;
        for(int x=x0;x<=x1;++x)
        {
            const double dx=std::max(0.,std::abs(q.x-(x+.5)*UnitSize)-.5*UnitSize);
            if(dx*dx+dy*dy>radius*radius) continue;
            const auto& strip=row[x];
            for(int k=0;k<strip.count;++k)
            {
                const auto& span=strip.spans[k];
                if(span.top>floorCap)
                {
                    hi=std::min(hi,int(span.bottom));
                    break;
                }
                lo=std::max(lo,int(span.top));
            }
        }
    }
    return {lo*.01,hi*.01};
}
bool Paving::CanStand(Vec& p,double h,double step,double radius) const
{
    const auto room=Room(p,step,radius);
    if(room.floor<NoFloor+.1 || p.z-room.floor>step+.108 || !room.fits(room.floor,h)) return false;
    p.z=room.floor;
    return true;
}
bool Paving::Path(Vec a,Vec b,double h,double radius) const
{
    const auto delta=b-a;
    const auto length=std::sqrt(delta.FlatSq());
    const int n=std::max(1,int(std::ceil(length/.155)));
    double z=a.z;
    for(int i=1;i<=n;++i)
    {
        Vec u=a+delta*(double(i)/n);
        u.z=z;
        if(!CanStand(u,h,StairRise,radius)) return false;
        z=u.z;
    }
    return std::abs(z-b.z)<.235;
}
std::vector<double> Paving::Levels(double x,double y) const
{
    std::vector<double> list;
    int a=int((x-origin.x)/UnitSize),b=int((y-origin.y)/UnitSize);
    if(a<0||b<0||a>=width||b>=height) return list;
    const auto& strip=grid[b*width+a];
    for(int i=0;i<strip.count;++i)
    {
        const double z=strip.spans[i].top*.01;
        if(z<-4.1||z>6.01||(i+1<strip.count && strip.spans[i+1].bottom*.01-z<FullHeight)) continue;
        Vec u{x,y,z};
        if(CanStand(u,FullHeight,StairRise,.302)) list.push_back(u.z);
    }
    return list;
}
Paving::Patch Paving::Difference(const Paving& base) const
{
    Patch result;
    if(width!=base.width || height!=base.height)return result;
    for(int i=0;i<width*height;)
    {
        if(grid[i]==base.grid[i]){++i;continue;}
        const int start=i++;
        const auto& value=grid[start];
        while(i<width*height && i-start<65535 && grid[i]==value && grid[i]!=base.grid[i])++i;
        result.runs.push_back({start,uint16_t(i-start),value.count});
        result.spans.insert(result.spans.end(),value.spans,value.spans+value.count);
    }
    return result;
}
void Paving::Apply(const Paving& base,const Patch& changes)
{
    *this=base;
    auto next=changes.spans.begin();
    for(const auto& run:changes.runs)
    {
        Strip value{};
        value.count=run.depth;
        std::copy_n(next,run.depth,value.spans);
        next+=run.depth;
        std::fill_n(grid.begin()+run.first,run.length,value);
    }
}
size_t Paving::Cost() const {return grid.capacity()*sizeof(Strip);}
}
