#include "Play/Arena.h"
#include <queue>

namespace Volga::Play
{
void Streets::Build(const Paving& floor,const District& map)
{
    origin={map.west+Spacing*.5,-map.depth+Spacing*.5,0.};
    width=int((map.east-map.west)/Spacing);
    height=int(2.*map.depth/Spacing);
    heads.assign(size_t(width)*height,-1);
    nodes.clear();
    links.clear();
    nodes.reserve(heads.size());
    links.reserve(heads.size());
    for(int y=0;y<height;++y) for(int x=0;x<width;++x)
    {
        const auto center=origin+Vec{x*Spacing,y*Spacing,0.};
        const int index=y*width+x;
        for(double z:floor.Levels(center.x,center.y))
        {
            const int id=int(nodes.size());
            nodes.push_back(Waypoint{center+Up*z});
            links.push_back(heads[index]);
            heads[index]=id;
            auto& here=nodes[id];
            for(int dy=-1;dy<=0;++dy) for(int dx=-1;dx<=1;++dx)
            {
                if((dy==0 && dx>=0)||x+dx<0||x+dx>=width||y+dy<0) continue;
                for(int j=heads[index+dy*width+dx];j!=-1;j=links[j])
                {
                    auto& neighbor=nodes[j];
                    if(std::abs(neighbor.p.z-z)>.78 || here.count>=8 || neighbor.count>=8) continue;
                    if(!floor.Path(here.p,neighbor.p,FullHeight,.302)) continue;
                    if(std::abs(neighbor.p.z-z)>.15 && !floor.Path(neighbor.p,here.p,FullHeight,.302)) continue;
                    here.next[here.count++]=j;
                    neighbor.next[neighbor.count++]=id;
                    break;
                }
            }
        }
    }
    // Pick the largest connected component. Isolated heaps, empty insides
    // of scenery and inaccessible roofs are never chosen as bot destinations.
    size_t largest=0;
    std::vector<int> queue;
    for(int i=0;i<int(nodes.size());++i)
    {
        if(nodes[i].island>=0) continue;
        nodes[i].island=i;
        queue.clear();queue.push_back(i);
        for(size_t k=0;k<queue.size();++k)
        {
            auto& curr=nodes[queue[k]];
            for(int j=0;j<curr.count;++j)
            {
                const int id=curr.next[j];
                if(nodes[id].island>=0) continue;
                nodes[id].island=i;
                queue.push_back(id);
            }
        }
        if(queue.size()>largest){largest=queue.size();Largest=i;}
    }
}
int Streets::Find(Vec p,double distance,int island) const
{
    int found=-1;
    double best=distance*distance;
    const int row0=std::max(0,int((p.y-distance-origin.y)/Spacing));
    const int row1=std::min(height-1,int(std::ceil((p.y+distance-origin.y)/Spacing)));
    const int col0=std::max(0,int((p.x-distance-origin.x)/Spacing));
    const int col1=std::min(width-1,int(std::ceil((p.x+distance-origin.x)/Spacing)));
    for(int y=row0;y<=row1;++y) for(int x=col0;x<=col1;++x)
    {
        for(int i=heads[y*width+x];i>=0;i=links[i])
        {
            const auto& node=nodes[i];
            if(island>=0 && node.island!=island) continue;
            const auto delta=node.p-p;
            double cost=delta.FlatSq()+3.*Square(delta.z);
            if(cost<best){found=i;best=cost;}
        }
    }
    return found;
}

Travel Streets::Route(const Paving& floor,Vec start,Vec end,std::span<const Avoid> danger) const
{
    Travel path;
    const int first=Find(start,2.68,Largest),last=Find(end,3.5,Largest);
    if(first<0||last<0) return path;
    struct Frontier
    {
        double score,distance;
        int id;
        bool operator<(const Frontier& other) const{return score>other.score;}
    };
    // All rooms in this process share immutable street geometry. Each worker
    // reuses its own temporary search storage when another soldier plans.
    thread_local std::vector<int> parent;
    thread_local std::vector<double> cost;
    cost.assign(nodes.size(),1.e12);
    parent.resize(nodes.size());
    std::priority_queue<Frontier> queue;
    const auto target=nodes[last].p;
    cost[first]=0.;
    parent[first]=-1;
    queue.push({0.,0.,first});
    while(!queue.empty())
    {
        const auto at=queue.top();
        queue.pop();
        if(at.distance>cost[at.id]) continue;
        ++path.visited;
        if(at.id==last) break;
        const auto& node=nodes[at.id];
        for(int j=0;j<node.count;++j)
        {
            const int next=node.next[j];
            const auto q=nodes[next].p;
            double delta=(node.p-q).Length();
            if(at.distance+delta>=cost[next]-1.e-7) continue;
            for(const auto& cue:danger)
            {
                if(cue.distance<=0.) continue;
                const double d=(q-cue.spot).Sq();
                if(d<Square(cue.distance))
                    delta+=cue.cost*(1.-d/Square(cue.distance));
            }
            const double value=at.distance+delta;
            if(value>=cost[next]-1.e-7) continue;
            cost[next]=value;
            parent[next]=at.id;
            queue.push({value+(q-target).Length(),value,next});
        }
    }
    if(cost[last]>=1.e11) return path;
    path.found=true;
    path.cost=cost[last];
    std::vector<Vec> raw;
    for(int n=last;n>=0;n=parent[n]) raw.push_back(nodes[n].p);
    // Pull the string through a few cells at a time, retaining turns behind
    // cover and checking the actual clearance at each shortcut.
    Vec here=start;
    for(int i=int(raw.size())-1;i>=0;)
    {
        int k=i;
        for(int j=i-1;j>=std::max(0,i-7);--j)
        {
            if(!floor.Path(here,raw[j],FullHeight,.296)) break;
            k=j;
        }
        here=raw[k];
        path.steps.push_back(here);
        i=k-1;
    }
    if((here-end).Sq()>.01 && floor.Path(here,end)) path.steps.push_back(end);
    return path;
}
size_t Streets::Cost() const
{
    return nodes.capacity()*sizeof(Waypoint)+(heads.capacity()+links.capacity())*sizeof(int);
}
}
