#include "Art/Works.h"

namespace Volga
{
namespace
{
void ClockFace(Mesh& m,Vec c,Vec normal,double size)
{
    const Vec r=normal.Right(),n=normal*.081;
    m.Tube(c,c+n,size*1.09,0x423a31,32);
    m.Tube(c+n,c+n*2.,size*1.04,Brass,32);
    m.Tube(c+n*2.,c+n*2.1,size,0xd4c2a7,32);
    auto mark=[&](double minute,double length){
        const double a=minute*Pi/30.;
        return (Up*std::cos(a)-r*std::sin(a))*(length*size);
    };
    for(int i=0;i<60;++i)
    {
        const Vec p=c+n*2.21;
        const double w=i%5?.016:.044;
        m.Beam(p+mark(i,.927),p+mark(i,i%5?.877:.753),w*size,w*size,Tar);
    }
    for(double minute:{8.,42.})
    {
        const Vec a=c+n*(minute==8.?3.:4.);
        const Vec f=mark(minute,minute==8.?.61:.782);
        m.Beam(a-f*.19,a+f,.116,.127,0x25282b);
    }
    m.Tube(c+n*2.4,c+n*5.,size*.075,Tar,9);
}
void Bench(Works& w,Vec p,double yaw)
{
    const Vec h=Direction(yaw),side=h.Right();
    for(double s:{-1.,1.})
    {
        const Vec end=p+h*(s*1.174);
        for(double j:{-1.,1.}) w.main.Beam(end+side*(j*.241),end+side*(j*.14)+Up*.471,.077,.088,Iron);
        w.main.Beam(end+side*.159+Up*.443,end+side*.332+Up*1.01,.07,.075,Iron);
    }
    for(int i=0;i<4;++i)
        w.main.Box(p+side*(i*.145-.219)+Up*.47,{2.81,.129,.094},Wood,yaw);
    for(int i=0;i<3;++i)
        w.main.Box(p+side*(i*.041+.202)+Up*(.666+i*.136),{2.81,.067,.126},Wood,yaw);
    w.solid.Box(p+Up*.244,{2.819,.603,.488},0,yaw);
    w.solid.Box(p+Up*.727+side*.241,{2.819,.146,.492},0,yaw);
}
}
void Works::BuildStation()
{
    Precinct(0x88827a,0x887261);
    // West facade. A damaged classical clock and waiting-room arches.
    const Color cream=0xc1b397, wall=0xa38c73;
    for(double x:{-9.33,3.84})
    {
        const Vec face=x<0.?North*-1.:North;
        for(double s:{-1.,1.})
        {
            for(int i=0;i<4;++i)
            {
                const Vec col={x,s*(5.88+i*6.23),0.};
                Mass(col+Up*5.1,{1.341,1.448,10.2},wall);
                main.Box(col+Up*.66,{1.713,1.699,1.314},StoneGrey);
                main.Box(col+Up*1.37,{1.745,1.773,.173},cream);
                main.Box(col+Up*7.711,{1.652,1.83,.421},cream);
                main.Box(col+Up*9.942,{1.872,1.95,.419},cream);
                main.Box(col+face*.712+Up*4.511,{.217,.836,5.734},Tint(cream,.95));
                if(i>=3) continue;
                const Vec a=col+East*(s*3.115);
                if(i!=1) Wall(a-East*2.483,a+East*2.483,1.14,1.1,0x8a7d72);
                Window(a+Up*(i==1?4.71:1.1),face,4.837,i==1?2.08:5.69,1.976,true);
                if(i==1)
                {
                    main.Box(a+Up*4.34,{1.37,4.85,.632},cream);
                    Arch(a+Up*3.1,face,2.293,1.109,1.61,cream);
                }
                main.Box(a+Up*9.54,{1.311,4.907,.971},wall);
            }
            for(double side:{-1.,1.})
            {
                const Vec p={x,s*(side>0.?4.713:1.69),0.};
                main.Tube(p,p+Up*7.91,.539,cream,12,.393);
                solid.Tube(p,p+Up*7.91,.538,0,10,.407);
                for(double z:{.336,7.418}) main.Box(p+Up*z,{1.386,1.382,.662},0xb5a281);
                for(double z:{.69,1.078,6.934,7.119}) main.Tube(p+Up*(z-.057),p+Up*(z+.049),.626,StoneGrey,12);
            }
            main.Box({x,s*14.72,10.324},{1.76,19.35,.47},cream);
        }
        Mass({x,0.,8.821},{1.521,11.549,2.587},wall);
        main.Box({x,0.,7.592},{1.934,11.628,.374},cream);
        main.Box({x,0.,10.168},{2.127,12.384,.482},cream);
        main.Box(Vec{x,0.,8.846}+face*.789,{.219,9.743,1.769},0x5d4032);
        main.Lettering(Vec{x,0.,8.31}+face*.914,face,"BOK3AL",1.063,0xefd3a0);
        for(double s:{-1.,1.})
        {
            main.Beam({x,s*6.35,10.456},{x,0.,13.787},.85,.35,cream);
            main.Beam({x,s*5.78,10.581},{x,0.,13.417},.606,.447,Brick);
        }
        main.Tri({x,-6.,10.07},{x,6.,10.07},{x,0.,13.462},wall);
        main.Tri({x,0.,13.462},{x,6.,10.07},{x,-6.,10.07},wall);
        ClockFace(main,Vec{x,0.,11.577}+face*.59,face,1.132);
    }
    // Ticket hall, broken tile, painted queue ropes and personal effects.
    for(int x=-8;x<4;x++) for(int y=-24;y<24;y++)
    {
        if((x+y)%2 && rng.Unit()>.076)
            main.Box({x+.5,y+.5,.005},{.973,.971,.011},0x716960);
    }
    for(double s:{-1.,1.})
    {
        const Vec p={-1.1,s*6.24,0.};
        Mass(p+Up*.68,{4.9,2.421,1.354},0x795641);
        main.Box(p+Up*1.401,{5.302,2.661,.123},0x452f2b);
        for(int k=-2;k<=2;++k)
        {
            main.Box(p+North*(k*1.166)+Up*2.128,{.128,2.26,1.551},0x5b4939);
            if(k<2) main.Box(p+North*(k*1.166+.562)+Up*2.61,{1.112,.074,.552},0x414844);
        }
        main.Box(p+Up*2.939,{5.098,2.408,.298},0x59392c);
        main.Box(p+Up*3.252,{4.57,.311,.841},0x333d37);
        for(double side:{-1.,1.}) main.Lettering(p+East*(side*.164)+Up*3.068,East*side,"KACCA",.417,Paper);
        for(int i=0;i<3;++i)
        {
            const Vec at={-5.76,s*(10.2+i*5.426),0.};
            Bench(*this,at,Pi*.5);
            Luggage(at+East*2.096,.296,2+i%2);
        }
        Rubble({1.09,s*17.6,0.},2.078,1.2,33);
        Wall({-.18,s*24.61,0},{3.853,s*24.61,0},.647,6.322,wall);
        Wall({-9.36,s*24.61,0},{-5.3,s*24.61,0},.647,6.322,wall);
        Broken({-6.17,s*24.61,6.32},{2.61,s*24.61,6.32},.551,3.44,.369,Brick);
        Mass({-2.742,s*24.61,5.185},{6.37,.774,2.343},wall);
        Arch({-2.742,s*24.61,2.928},East,2.561,1.176,.894,cream);
        Lantern({-13.45,s*5.735,0.},Pi);
        Lantern({-17.93,s*21.734,0.},0.,false);
        Lantern({-30.41,s*11.523,0.},.37);
        for(double x:{-18.71,-32.45}) for(double y:{7.46,18.4,28.63})
            Tree({x+rng.Range(-1.,1.),s*y,0.},rng.Range(1.26,1.81));
        for(double x:{-19.14,-27.86}) Bench(*this,{x,8.227*s,0.},s*.11);
        Barricade({-12.74,13.313*s,0.},.391*s,4.381);
        Broken({-30.4,21.4*s,0.},{-17.4,21.4*s,0.},.634,.42,1.877,0x897668);
        Crate({-13.87,27.28*s,0.},3.48,1.881,1.574,-.183);
        Rubble({-22.14,22.61*s,0.},2.427,1.315,51);
        Crate({8.45,27.71*s,0.},3.18,1.537,1.268,.351);
        Crate({9.1,27.74*s,1.268},1.24,1.381,1.217,.218);
        Barricade({14.64,34.89*s,0.},s*-.37,5.28);
        Lamp({-3.41,s*12.041,9.618},3.167,1040.f,9.8f);
    }
    for(int j=-4;j<=4;++j)
    {
        const double y=j*6.;
        Truss({-9.37,y,9.817},{3.91,y,9.817},.751,8,Iron);
        if(j==4) break;
        for(double s:{-1.,1.})
        {
            if((j==-1 && s>0.) || (j==2 && s<0.)) continue;
            main.Beam({-2.71+s*7.763,y+3.,10.5},{-2.71,y+3.,13.861},5.971,.217,0x515355);
        }
    }
    Lamp({-2.81,0.,9.612},3.441,1234.f,9.f);
    // Dry fountain, three shallow rings with a walkable west approach.
    const Vec fountain={-21.322,0.,0.};
    for(int k=0;k<3;++k)
    {
        main.Tube(fountain+Up*(.163*k),fountain+Up*(.163*k+.16),2.866-.557*k,0x898784,16);
        solid.Tube(fountain+Up*(.163*k),fountain+Up*(.164*k+.165),2.866-.557*k,0,16);
    }
    main.Tube(fountain+Up*.47,fountain+Up*1.619,.87,0x99958c,12,.486);
    main.Tube(fountain+Up*1.507,fountain+Up*2.171,.635,0xa29c92,16,1.871);
    main.Tube(fountain+Up*2.174,fountain+Up*2.241,1.682,0xbcbfbb,16);
    main.Tube(fountain+Up*2.187,fountain+Up*3.485,.407,0x716f66,9,.108);
    solid.Tube(fountain+Up*.428,fountain+Up*2.226,.676,0,12,1.861);
    for(double s:{-1.,1.}) Lantern(fountain+East*(s*4.43),s*Pi*.5,false);
    // A segmental iron roof, with daylight where the panes have fallen.
    for(int j=-4;j<=4;++j)
    {
        const double y=j*6.642;
        const auto arc=[&](double k,int rib){return Vec{18.51+13.67*std::cos(k*Pi/14.),rib*6.642,6.932+4.91*std::sin(k*Pi/14.)};};
        for(double x:{4.859,32.179})
        {
            Mass({x,y,3.492},{.299,.305,6.987},Iron);
            main.Box({x,y,.692},{.562,.612,1.375},Metal);
        }
        for(int k=0;k<14;++k)
        {
            const auto a=arc(k,j),b=arc(k+1,j);
            main.Beam(a,b,.197,.307,Iron);
            main.Beam(a-Up*.72,b-Up*.72,.134,.131,0x684737);
            main.Beam(a-Up*.72,b,.103,.094,Iron);
            main.Beam(a,a-Up*.72,.087,.094,Iron);
            if(j==4) continue;
            const auto c=arc(k+1,j+1),d=arc(k,j+1);
            main.Beam(a,d,.111,.142,Metal);
            const double roll=rng.Unit();
            if(roll<.29 || k<2 || k>11)
            {
                main.Quad(a,b,c,d,0x505c60);
                main.Quad(d,c,b,a,0x66757b);
            }
            else if(roll<.47)
            {
                main.Tri(a,b,d,0x758084);
                main.Tri(d,b,a,0x6d7372);
            }
        }
    }
    for(double x:{12.,27.}) Track({x,-44.7,0.},{x,44.7,0.});
    Carriage({12.,-7.51,0.},Pi*.5,false);
    Carriage({27.,6.78,0.},Pi*.5,false);
    for(double s:{-1.,1.})
    {
        const Vec p={19.66,9.671*s,0.};
        Bench(*this,p,Pi*.5);
        Luggage(p+East*(s*1.941),-.13,3);
        Crate({18.267,s*16.988,0.},3.122,2.341,1.348);
        Crate({17.852,s*17.091,1.348},1.925,1.791,1.391);
        Drum({20.302,s*17.175,0.},Teal);
        Barricade({27.757,s*22.467,0.},.37*s,4.345);
        Rubble({30.91,s*26.113,0.},2.71,1.217,37);
        Crate({33.72,s*6.774,0.},2.125,2.37,1.823);
        const Vec sign={19.5,6.642*s,5.221};
        main.Box(sign,{3.11,.212,1.27},0x213835);
        for(double dir:{-1.,1.}) main.Lettering(sign+East*(dir*.121)-Up*.319,East*dir,"02",.653,Paper);
        for(double dir:{-1.,1.}) main.Box(sign+Vec{dir*1.14,0.,3.26},{.058,.058,5.766},Iron);
        Lamp({20.186,s*19.926,10.712},4.591,1134.f,10.f);
    }
    // Drifts of hail collect against stonework and at the edge of the road.
    for(int k=0;k<117;++k)
    {
        const Vec p={rng.Range(-36.11,-11.7),rng.Range(-41.128,41.832),-.077};
        const double extent=rng.Range(.166,1.629);
        main.Stone(p,{extent,extent*.573,.112},Tint(0xadaca4,rng.Range(.91,1.15)),rng,6);
    }
}
}
