#include "Art/Works.h"

namespace Volga
{
namespace
{
// Sample a continuous cloud field over the hemisphere. At the horizon the
// cloud deck compresses into overlapping bands above the smokestacks.
double CloudField(double x,double y)
{
    const int u=int(std::floor(x)),v=int(std::floor(y));
    const auto corner=[](int a,int b) {
        uint32_t h=uint32_t(a)*0x7feb352du+uint32_t(b)*0x846ca68bu+0xd638fe0bu;
        h=(h^(h>>16))*0x21f0aaadu;
        h=(h^(h>>15))*0x735a2d97u;
        return (h^(h>>15))*(1./4294967296.);
    };
    const double t=Smooth(0.,1.,x-u),s=Smooth(0.,1.,y-v);
    const auto row=[&](int b){ return corner(u,b)*(1.-t)+corner(u+1,b)*t; };
    return row(v)*(1.-s)+row(v+1)*s;
}
Color Cloud(Vec p)
{
    const double d=p.z+.16;
    const double x=(p.x*.94+p.y*.34)/d, y=(p.y*.94-p.x*.34)/d;
    const double a=CloudField(2.14*x+8.,y*1.8-3.);
    const double b=CloudField(x*5.44+1.4*a,3.*y+.37*a);
    const double c=CloudField(11.7*x-2.*b,6.41*y+2.41*b);
    const double lid=Smooth(.23,.75,a*.52+b*.32+c*.16);
    // A weak pearly opening towards the light, with no visible disc.
    const double leak=std::pow(std::max(0.,p.Dot(Direction(218.*Deg,36.*Deg))),5.5);
    const double breaks=(1.-lid)*.63+leak*.31;
    const Color shade=Mix(0x525d69,0xb9bcb9,breaks);
    const Color horizon=Mix(0xabafb0,0xc3bfb7,.69*leak+.29*b);
    return Mix(horizon,shade,Smooth(.019,.71,p.z)*.88+.105);
}
void CloudDeck(Mesh& sky)
{
    constexpr int around=112, high=27;
    const auto vertex=[](int i,int j) {
        const double az=Pi*2.*(i+.45*(j%2))/around;
        const double el=Pi*.5*std::pow(double(j)/high,1.38);
        return Direction(az,el);
    };
    std::array<int,around> last{},next{};
    for(int j=0;j<=high;++j)
    {
        for(int i=0;i<around;++i)
        {
            const Vec v=vertex(i,j);
            next[i]=sky.Add(v*660.,v*-1.,Cloud(v));
        }
        for(int i=0;i<around;++i)
        {
            const int k=(i+1)%around;
            if(j==0)
            {
                const Vec a=vertex(i,0)*660., b=vertex(k,0)*660.;
                sky.Card(a-Up*640.,b-Up*640.,b,a,0x48494c,Cloud(vertex(k,0)),Unit(a)*-1.);
            }
            else
            {
                sky.Face(last[i],next[i],last[k]);
                if(j<high) sky.Face(last[k],next[i],next[k]);
            }
        }
        last=next;
    }
}
}

void Works::BuildSky()
{
    CloudDeck(sky);
    // The high windows look down past the back wall. Continue the yard
    // beneath the skyline, leaving the cellar and the walkable scene clear.
    const auto apron=[&](double x0,double y0,double x1,double y1) {
        distant.Quad({x0,y0,-.27},{x1,y0,-.27},{x1,y1,-.27},{x0,y1,-.27},0x534c46);
    };
    const auto& city=Block(district);
    const bool river=district==Landing;
    if(!river) apron(city.east-.05,-142.,142.,142.);
    apron(-142.,-142.,city.west+.05,142.);
    for(double sign:{-1.,1.})
    {
        apron(city.west+.05,sign<0.?-142.:city.depth-.05,city.east-.05,sign<0.?-city.depth+.05:142.);
        if(district!=WorksBlock) continue;
        const double y=sign*15.6;
        // Rail siding and abandoned loading sheds beyond the glazing.
        distant.Box({21.,y,-.21},{1.32,31.17,.53},0x68594c);
        for(double side:{-1.,1.})
            distant.Box({21.+side*.65,y,.084},{.072,31.17,.126},Iron);
        for(int j=0;j<13;++j)
            distant.Box({21.,y+sign*(j-6)*2.4,.044},{2.1,.19,.091},0x443a34);
        for(int k=0;k<3;++k)
        {
            const Vec base{32.+sign*2.,sign*(5.2+12.8*k),-.25};
            const double h=k==1?3.47:5.41;
            distant.Box(base+Up*(h*.5),{11.5,10.9,h},k==1?0x65433b:0x74493e);
            distant.Box(base+Up*(h+.071),{12.1,11.38,.18},Iron);
            for(double side:{-1.,1.})
                distant.Box(base+Vec{-5.77,side*2.,h-.99},{.13,3.21,1.24},0x29292c);
        }
    }
    Random clouds{728391};
    // The silhouettes are deliberately cheaper beyond the perimeter.
    const auto stack=[&](Vec foot,double h,double radius,bool red)
    {
        const Color c=red?0x874633:0x584d4c;
        distant.Tube(foot,foot+Up*(h*.7),radius,c,10,radius*.696);
        for (int i=0;i<5;++i)
        {
            const Vec a=foot+Up*(h*(.7+i*.06));
            distant.Tube(a,a+Up*(h*.06),radius*(.696-.014*i),i%2?0xe8d4b6:c,10,radius*(.682-.014*i));
        }
        for (double fraction:{.31,.6,.975})
            distant.Tube(foot+Up*(h*fraction),foot+Up*(h*fraction+.25),radius*(1.07-.37*fraction),Iron,10);
        vents.push_back(foot+Up*h);
    };
    if(!river)
    {
        stack({city.east+9.,14.2,0},25.71,2.19,true);
        stack({city.east+28.,-30.5,0},29.,1.84,false);
        stack({city.east+21.,-36.,0},24.69,1.81,true);
    }
    stack({-31.,city.depth+11.,0},35.,2.42,true);
    stack({city.west-9.,32.,0},24.,2.29,false);
    stack({-48.27,-68.96,0},40.,3.86,true);
    for(int i=0;i<43;i++)
    {
        const double yaw=2.*Pi*i/43.;
        const double r=clouds.Range(69.,99.);
        const Vec p=city.Center()+Direction(yaw)*r;
        if(river && p.x>22.) continue;
        const double dx=clouds.Range(12.,24.),dy=clouds.Range(12.,25.);
        const bool mill=i%5==3;
        const double level=mill?4.92:3.08;
        const int floors=int(clouds.Range(mill?2.:3.,mill?3.8:7.6));
        const double h=level*floors+.26;
        const Color c=Mix(mill?0x463f42:0x624d45,i%4==1?0xb0a08a:0x994c3e,clouds.Unit());
        distant.Box(p+Up*(h*.5-.15),{dx,dy,h+.3},c);
        // Darkened window reveals on the two faces seen from this block. Flat
        // cards keep both sides of the skyline cheaper than boxed panes.
        for(int face=0;face<2;++face)
        {
            const Vec n=face?Vec{0.,p.y>0.?-1.:1.,0.}:Vec{p.x>city.Center().x?-1.:1.,0.,0.};
            const Vec side=n.Right();
            const double width=face?dx:dy,depth=(face?dy:dx)*.5;
            const int bays=int(width/(mill?3.:2.73));
            const double span=width/bays;
            for(int j=0;j<bays;++j)
            {
                const Vec q=p+side*(span*(j+.5)-width*.5)+n*depth;
                const bool burnt=clouds.Unit()<.267;
                if(burnt)
                {
                    const Vec end=q+n*.046;
                    const double sooty=clouds.Range(1.,.79*h);
                    const Vec w=side*(span*.497);
                    distant.Card(end-w+Up*sooty,end+w+Up*sooty,end+w+Up*h,end-w+Up*h,c,0x322f30,n);
                }
                for(int k=0;k<floors;++k)
                {
                    if(clouds.Unit()<.065) continue;
                    const Vec a=q+n*.117+Up*(.69+level*k);
                    const Vec w=side*(span*(mill?.396:.233)),rise=Up*(level*(mill?.69:.56));
                    const Color pane=burnt?0x19191c:clouds.Unit()<.017?0xcb753d:0x302e35;
                    distant.Quad(a-w,a+w,a+w+rise,a-w+rise,pane);
                }
            }
            if(i%4==0)
            {
                for(int j=0;j<bays;j+=2)
                {
                    const Vec foot=p+side*(span*(j+.5)-width*.5)+n*(depth-.24)+Up*h;
                    const double peak=clouds.Range(.78,4.38);
                    distant.Beam(foot-Up*.23,foot+Up*peak,.68,.72,Tint(c,.75));
                    distant.Beam(foot+Up*peak,foot+side*clouds.Range(.65,2.94)+Up*clouds.Range(.23,2.19),.22,.28,Iron);
                }
            }
        }
        if(i%4)
        {
            distant.Box(p+Up*(h+.04),{dx+.39,dy+.39,.38},0x413b3b);
            if(mill)
            {
                for(int k=0;k<4;++k)
                {
                    const Vec a=p+Vec{0.,(k-1.5)*dy*.25,h+.12};
                    distant.Beam(a-Vec{0.,dy*.119,0.},a+Vec{0.,dy*.108,2.14},dx-.21,.44,Iron);
                    distant.Box(a+Vec{0.,dy*.107,.98},{dx-.34,.33,1.96},0x323338);
                }
            }
            else
            {
                const double vent=clouds.Range(1.38,3.69);
                for(int j=0;j<3;++j)
                {
                    const Vec chimney=p+Vec{dx*.36,(j-1)*dy*.36,h+vent};
                    distant.Box(chimney-Up*(vent*.5),{1.08,1.56,vent},Tint(c,.75));
                    distant.Box(chimney,{1.25,1.74,.34},Iron);
                }
            }
        }
    }
    for (double s:{-1.,1.})
    {
        const Vec c={city.west-13.,s*12.4,0};
        distant.Box(c+Up*4.27,{9.43,20.,8.54},0x8f5040);
        for(int k=0;k<8;k++)
        {
            const Vec a=c+Vec{4.695,-8.75+k*2.5,0};
            distant.Box(a+Up*4.9,{.38,.4,9.81},0x81412e);
            distant.Box(a+Vec{0,1.18,5.31},{.15,1.41,3.54},0x343440);
        }
        for(int i=0;i<5;++i)
        {
            const Vec q={4.,s*(city.depth+9.5+i*6.),10.7};
            distant.Beam(q-North*15.,q+North*15.,.31,.41,Iron);
            distant.Beam(q-North*15.,q+Up*5.23,.31,.37,Iron);
            distant.Beam(q+North*15.,q+Up*5.23,.31,.37,Iron);
            for(double side:{-1.,1.}) distant.Box(q+Vec{side*15.,0,-5.35},{.56,.56,10.77},Brick);
        }
    }
}
}
