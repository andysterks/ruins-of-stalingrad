#include "Art/Rain.h"
#include "Art/Works.h"

namespace Volga
{
namespace
{
struct Basin
{
    Vec center;
    double rx,ry,angle;
};

// The outside follows the shallow contours of the ground. Vary the radius
// with two frequencies so the silhouette has coves as well as chipped edges.
void Pool(Mesh& water,Mesh& ground,Random& r,Basin basin)
{
    const auto [p,a,b,yaw]=basin;
    const Vec u=Direction(yaw), v=u.Right();
    constexpr int count=21;
    const double phase=r.Unit()*Pi*2.;
    const double skew=r.Range(-.21,.21);
    const Vec foot=p-Up*.0027;
    const int center=water.Add(p,Up,0xfffffe);
    for(int i=0;i<count;++i)
    {
        const double t=i*2.*Pi/count;
        const double d=r.Range(.85,1.12)+.135*std::cos(3*t+phase)+.118*std::sin(5.*t+phase);
        const Vec s=u*(std::cos(t)*a*d)+v*(std::sin(t)*b*d+skew*b*std::cos(t));
        water.Add(p+s*r.Range(.85,.94),Up,0xffffff);
        water.Add(p+s,Up,0x8b0000);
    }
    for(int i=0;i<count;++i)
    {
        const int j=(i+1)%count;
        const int s=center+1+2*i,t=center+1+2*j;
        water.Face(center,s,t);
        water.Face(s,s+1,t+1);
        water.Face(s,t+1,t);
        const auto point=[&](int k){return water.vertices[center+2+2*k].Point();};
        const Vec l=point(i),h=point(j);
        const double edge=.036+.012*std::cos(i*Pi*6./count);
        const double next=.036+.012*std::cos(j*Pi*6./count);
        ground.Quad(foot+(l-p)*.92,foot+(l-p)*(1.+edge),foot+(h-p)*(1.+next),foot+(h-p)*.92,
            p.x<-8.?0x524d46:0x5b5853);
    }
}

// A few wet leaves matted against rails and brickwork.
void Leaf(Mesh& slab,Random& r,Vec p)
{
    const Vec axis=Direction(r.Unit()*2.*Pi);
    const Vec l=axis*r.Range(.035,.107);
    const Vec across=axis.Right()*r.Range(.014,.038);
    const Vec spine=p+Up*r.Range(.004,.012);
    const Color ochre=Mix(0x553a25,0xab753c,r.Unit());
    slab.Tri(p-l,spine,p+across,ochre);
    slab.Tri(p+across,spine,p+l,ochre);
    slab.Tri(p+l,spine,p-across,Tint(ochre,.76));
    slab.Tri(p-across,spine,p-l,Tint(ochre,.76));
}
}

Mesh MakeRunoff(Mesh& ground,int district)
{
    Mesh water;
    Random r{10432};
    const District& area=Block(district);
    const double last=district==WorksBlock?-23.:area.east;
    for(int i=0;i<97;++i)
    {
        const Vec point{r.Range(area.west+1.8,last-1.8),r.Range(-area.depth+1.8,area.depth-1.8),.008};
        if(i%4==0 || (district==WorksBlock && i%7==0))
            Pool(water,ground,r,{point,r.Range(.49,1.77),r.Range(.24,.83),r.Range(0.,Pi)});
        for(int j=0;j<10;++j)
            Leaf(ground,r,point+Direction(r.Range(0.,2.*Pi))*r.Range(.09,1.7)+Up*(.00027*j));
    }
    if(district!=WorksBlock) return water;
    r=Random{10432};
    // Footprints are authored in metres at the height of the visible paving.
    // Only the upper sheet in the shell hole meets a sloping surface.
    const Basin basins[]={
        {{-10.11,-1.88,.003},1.28,.814,.28},{{-10.48,-.28,.002},.41,.228,.38},
        {{-9.52,-3.14,.002},.39,.617,-.31},{{-9.87,2.31,-.195},.946,.91,-.13},
        {{-15.28,1.036,.002},.722,1.176,.22},{{-15.005,-3.32,.003},.582,1.53,.025},
        {{-15.168,-12.49,.003},.812,1.95,.083},{{-15.99,-20.48,.003},1.577,1.103,.907},
        {{-15.42,19.71,.003},1.097,2.03,.12},{{-11.59,25.92,.003},.831,2.43,.205},
        {{-9.93,10.769,.003},.585,1.566,.271},{{-9.4,-16.49,.003},.651,1.214,.025},
        {{-21.63,2.742,.003},.626,1.899,.137},{{-19.391,21.63,.003},.966,.539,.03},
        {{-18.752,-26.016,.003},1.179,1.421,-.217},
        {{-6.042,.643,.0127},1.299,1.786,-.259},{{-6.047,-1.972,.0125},.853,.476,.16},
        {{-4.273,-2.215,.013},.66,.33,-.42},{{-4.62,2.534,.0127},.383,.133,-.21},
        {{-.283,-1.23,.0126},1.602,2.312,-.322},{{1.89,-1.42,.0125},.621,.38,-.24},
        {{.842,2.558,.0126},.988,.362,.37},{{2.354,4.43,.0125},1.79,1.132,-.85},
        {{-5.273,14.11,.0127},1.282,1.423,.22},{{-3.791,-14.955,.0125},1.43,.897,.07},
        {{-4.224,27.56,.007},1.87,1.89,-.22},{{-3.84,30.47,.006},.54,.269,.213},
        {{-.212,29.022,.007},1.577,.657,.17},{{-5.642,-29.6,.007},1.413,1.205,.072},
        {{6.462,-25.691,.007},.836,1.492,.49},{{8.381,2.196,WalkZ+.019},.664,1.837,.12},
        {{8.304,-2.85,WalkZ+.019},.541,.877,.32},
        {{CellarX,-5.241,CellarZ+.007},.749,1.403,.164},
        {{CellarX+.642,1.592,CellarZ+.007},.7,1.87,-.207}
    };
    for(const Basin& basin:basins) Pool(water,ground,r,basin);
    for(double side:{-1.,1.})
    {
        // Long dark rain tracks run down the yard alongside the wagons.
        for(double lane:{-15.31,-10.924,-21.416})
            for(int i=0;i<7;++i)
            {
                const Vec p{lane+r.Range(-.14,.14),side*(i*4.51+2.89),-.00244};
                if(lane>-12. && std::abs(p.y)<5.) continue;
                const Vec a=East*r.Range(.69,2.18),b=North*r.Range(.056,.24);
                ground.Quad(p-a-b,p-a+b,p+a+b*.23,p+a-b*.86,0x524b44);
            }
        // Aggregate pockets of leaf litter instead of evenly sprinkling it.
        for(int i=0;i<31;i++)
        {
            const Vec p{r.Range(-11.51,-8.19),r.Range(4.57,32.71)*side,.002};
            const int count=int(r.Range(5.,13.));
            for(int j=0;j<count;++j)
                Leaf(ground,r,p+Direction(r.Unit()*2.*Pi)*r.Range(.02,.611)+Up*(.00033*j));
        }
        for(double x:{-9.99,-6.48,-4.44})
        {
            const Vec p{x,side*(x<-8.?3.792:3.312),x<-8.?.007:.018};
            for(int i=0;i<14;i++)
                Leaf(ground,r,p+Direction(r.Unit()*2.*Pi)*r.Range(.04,1.3)+Up*(.00042*i));
        }
    }
    return water;
}
}
