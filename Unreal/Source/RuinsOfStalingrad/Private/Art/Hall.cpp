#include "Art/Works.h"

namespace Volga
{
namespace
{
// Extrude one tread. The worn edge shares its boundary with the steel
// instead of drawing a second box over the same front and top faces.
void GalleryTread(Mesh& mesh,Vec at,double depth,double half)
{
    constexpr Color steel=0x5d6768, edge=0xb5874b;
    const Vec across=East*half;
    const Vec rear=at+North*depth, bottom=Up*.092;
    const Vec profile[]={at,at+North*.044,rear,rear-bottom,at-bottom,at-Up*.044,at};
    const Color paint[]={Tint(edge,1.035),Tint(steel,1.035),steel,Tint(steel,.84),steel,edge};
    for(int i=0;i<6;++i)
        mesh.Quad(profile[i]-across,profile[i+1]-across,profile[i+1]+across,profile[i]+across,paint[i]);
    mesh.Quad(at+across,rear+across,rear+across-bottom,at+across-bottom,steel);
    mesh.Quad(at-across-bottom,rear-across-bottom,rear-across,at-across,steel);
}
}
void Works::BuildHall()
{
    // The slab overlaps the yard paving by one centimetre to keep the sill flush.
    Mass({1.25,0,-.16},{18.5,44,.32},Floor);
    for(int x=0;x<9;x++) for(int j=-11;j<11;j++)
    {
        const double a=-8.+x*2.05, b=2.*j;
        const Vec v={a+.007,b+.007,.006};
        const Color c=Tint(Floor,rng.Range(.91,1.15));
        main.Quad(v,v+North*2.036,v+North*2.036+East*1.986,v+East*1.986,c);
    }

    // Two storeys of rolled-steel window frames on the north wall.
    Wall({HallBack,-22.,0},{HallBack,22.,0},.55,1.,Brick);
    Wall({HallBack,-22.,3.6},{HallBack,22.,3.6},.56,1.39,Brick);
    Wall({HallBack,-22.,8.52},{HallBack,22.,8.52},.56,.55,Brick);
    main.Box({HallBack,0.,9.09},{.85,44.3,.19},0x886756);
    for(int k=-5;k<=5;k++)
    {
        const double y=k*4.;
        Wall({HallBack,y-.45,1.},{HallBack,y+.45,1.},.6,2.6,Brick);
        Wall({HallBack,y-.45,4.99},{HallBack,y+.45,4.99},.68,3.53,Brick);
        main.Box({HallBack-.06,y,4.33},{.78,.52,8.65},Tint(Brick,1.04));
        main.Box({HallBack,y,8.79},{.98,1.,.43},Lintel);
        if (k==5) continue;
        Window({HallBack,y+2.,.99},-1.*North,3.1,1.80,.58,true);
        Window({HallBack,y+2.,4.99},-1.*North,3.1,2.39,.84,true);
    }
    solid.Box({HallBack+.045,0.,4.5},{.14,44.,9.},0);
    for (double side:{-1.,1.}) Wall({HallBack,side*20.,0},{HallBack,side*22.,0},.6,8.98,Brick);
    // A continuous gallery, with a stair at each end. The hidden ramp has
    // the same rise and run as the tread noses. No per-tread capsule jolts.
    Mass({8.74,0,WalkZ-.116},{3.48,36.,.232},0x4e5759);
    for(int i=-12;i<12;++i)
    {
        const double y=1.5*i+.75;
        main.Box({8.71,y,WalkZ+.006},{3.4,1.474,.011},Tint(0x535d60,rng.Range(.89,1.11)));
        if(i%2==0)
        {
            main.Box({8.62,y,3.88},{3.43,.15,.25},Iron);
            main.Beam({7.16,y,3.83},{10.26,y,2.32},.14,.16,Iron);
        }
    }
    main.Box({7.055,0,3.979},{.21,36.,.41},Iron);
    main.Box({6.932,0.,4.12},{.045,36.,.055},0xd49942);
    Rail({7.06,-14.42,WalkZ},{7.06,14.42,WalkZ},1.08);
    const double x0=-.22, x1=7.02, span=x1-x0, half=1.16;
    for(double side:{-1.,1.})
    {
        const double y=side*StairY;
        const Vec start={x0,y,0.}, end={x1,y,WalkZ};
        Rail({7.06,side*16.78,WalkZ},{7.06,side*18.,WalkZ},1.08);
        Rail({7.,side*17.98,WalkZ},{10.29,side*17.98,WalkZ},1.08);
        const int n=24;
        for(int j=1;j<=n;++j)
        {
            const Vec q=start+(end-start)*(double(j)/n);
            const Vec nose=q-North*(span/n+.009);
            GalleryTread(main,nose,j==n?7.-nose.x:span/n+.018,half);
        }
        const Vec e=East*half, thick=Up*.20, h=Up*.082;
        const Vec a=start+h, b=end+h;
        solid.Quad(a-e,b-e,b+e,a+e,0);
        solid.Quad(a+e-thick,b+e-thick,b-e-thick,a-e-thick,0);
        for (double sign:{-1.,1.})
        {
            const Vec o=e*sign;
            Rail(start+o,end+o,1.0);
            main.Beam(start+o-Up*.105,end+o-Up*.105,.133,.265,Iron);
            // Close the thin stringer sides so jumping out from below is safe.
            const Vec l=(sign<0.?a:b)+o,r=(sign<0.?b:a)+o;
            solid.Quad(l-thick,r-thick,r,l,0);
        }

        // The open south wall has a wide breach, a narrower doorway, then
        // a section of shell-damaged factory glazing towards each end.
        const double x=-8.;
        Broken({x,5.3*side,0},{x,9.55*side,0},.71,.47,6.69,Brick);
        Wall({x,9.55*side,0},{x,12.8*side,0},.68,7.3,Brick);
        Wall({x,12.8*side,3.34},{x,16.6*side,3.34},.68,3.96,Brick);
        main.Box({x,14.7*side,3.32},{.81,4.22,.27},Lintel);
        for(double y0:{12.82,16.58})
            main.Box({x-.4,y0*side,1.59},{.21,.29,3.18},0x674638);
        Wall({x,16.6*side,0},{x,22.*side,0},.68,1.54,Brick);
        Wall({x,16.6*side,1.54},{x,17.6*side,1.54},.68,5.76,Brick);
        Wall({x,20.8*side,1.54},{x,22.*side,1.54},.68,5.76,Brick);
        Window({x,19.2*side,1.53},North,3.2,2.58,.91,true);
        solid.Box({x,19.2*side,3.64},{.12,3.2,4.32},0);
        Wall({x,17.6*side,5.27},{x,20.8*side,5.27},.68,2.03,Brick);
        main.Box({x,15.77*side,7.37},{.91,12.54,.16},0x7d6757);
        main.Box({x-.35,11.12*side,4.7},{.08,2.0,1.43},Mix(Brick,Paper,.14));
        main.Lettering({x-.4,11.12*side,4.28},North*-1.,side<0.?"01":"02",.84,Paper);
        Rubble({x-.24,5.74*side,0},1.45,.94,41);
        Rubble({x-.73,10.74*side,0},1.7,1.29,38);
        Rubble({x-1.22,8.12*side,0},1.2,.51,14);
        Rubble({x+.51,18.97*side,0},1.6,.96,25);

        // Raised workshop doors open to the adjacent wings.
        const double wallY=side*22.;
        for(const auto& ab:std::array<std::array<double,2>,3>{{{-8.,-5.4},{-2.,4.28},{7.66,10.5}}})
            Wall({ab[0],wallY,0},{ab[1],wallY,0},.56,7.6,Brick);
        for(const double d:{-3.7,5.97})
        {
            Wall({d-1.7,wallY,3.6},{d+1.7,wallY,3.6},.56,4.,Brick);
            main.Box({d,wallY,3.61},{3.81,.77,.27},Lintel);
            for(double k:{-1.,1.}) main.Box({d+1.72*k,wallY,1.8},{.19,.79,3.6},0x66554b);
            main.Box({d,wallY-.31*side,4.65},{2.79,.15,1.24},0x3f5357);
            main.Lettering({d,wallY-.407*side,4.28},East*(-side),side<0.?"01":"02",.74,Paper);
        }
        Window({1.1,wallY-.32*side,1.25},East*(-side),3.5,2.66,.81,true);
        main.Box({1.1,wallY-.302*side,2.84},{3.5,.062,3.72},0x423e3b);

        Machine({-3.64,6.98*side,0.},side<0.?0.:Pi);
        Machine({3.84,7.81*side,0.},side*.28,true);
        Crate({-6.1,11.2*side,0},1.51,1.06,1.26,.13*side);
        Drum({-5.6,10.1*side,0},Teal);
        Drum({-6.44,9.78*side,0},Rust);
        Spool({-.8,19.46*side,0},side*.27,1.13);
        Crate({3.21,12.02*side,0},1.72,1.24,1.13,-.06);
        Crate({3.02,12.05*side,1.13},1.06,.77,.75,.11);
        Crate({3.14,10.66*side,0},1.26,.89,.92,-.29);
        Crate({8.87,6.58*side,0},1.2,1.17,1.33,.06);
        Lamp({7.96,7.35*side,3.83},.37,248,3.5f);
        Lamp({7.96,14.44*side,3.83},.34,295,3.6f);
    }

    // A partially collapsed sawtooth roof reveals large wedges of sky.
    for(int truss=-3;truss<=3;truss++)
    {
        const double y=truss*6.8;
        if(truss==0) continue;
        const Vec l={-8.,y,7.5}, r={10.5,y,8.91}, peak={1.45,y,11.3};
        const auto ridge=[&](double t){return t<.5?l+(peak-l)*(2.*t):r+(peak-r)*(2.-2.*t);};
        const Vec bottom={-8.,y,7.51};
        main.Beam(bottom,{10.5,y,7.51},.19,.23,Iron);
        main.Beam(l,peak,.2,.24,Iron);
        main.Beam(peak,r,.2,.24,Iron);
        for(int j=0;j<8;++j)
        {
            const Vec foot=bottom+North*(18.5*j/8.);
            if(j>0) main.Beam(foot,ridge(j/8.),.122,.125,Iron);
            main.Beam(j>=4?foot:foot+North*(18.5/8.),ridge((j>=4?j+1.:j)/8.),.1,.115,Iron);
        }
        main.Box({-7.72,y,3.84},{.28,.34,7.67},Iron);
        if(std::abs(truss)==1)
        {
            solid.Box({-7.72,y,3.84},{.28,.34,7.67},0);
            main.Beam({-7.72,y,5.64},{-5.58,y,7.5},.2,.20,Iron);
        }
        main.Box({10.06,y,7.96},{.2,.26,1.97},Iron);
        if(truss==3 || truss==-1) continue;
        for (int j=0;j<10;j++)
        {
            const Vec k={0,(j+.5)*.68,.17};
            const double stop=rng.Unit()>.26?1.:rng.Range(.65,.98);
            if(std::abs(truss)>1 || truss==-2)
                main.Beam(ridge(rng.Range(0.,.12))+k,peak+k,.67,.078,Tint(0x525961,rng.Range(.82,1.15)));
            main.Beam(peak+k,ridge(stop)+k,.67,.08,Tint(0x424951,rng.Range(.81,1.12)));
        }
    }
    for(double x:{1.45,6.,9.7})
        main.Box({x,0.,11.27-(x-1.45)*.26},{.165,41.,.152},0x514641);
    for (double y:{-20.4,-13.6,13.6,20.4})
        Lamp({-1.24,y,7.48},1.46,415,5.5f);
}
}
