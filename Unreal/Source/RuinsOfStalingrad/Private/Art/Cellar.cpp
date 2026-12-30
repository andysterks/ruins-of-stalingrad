#include "Art/Works.h"

namespace Volga
{
void Works::BuildCellar()
{
    // Stair openings cut all the way through the yard's foundation. There
    // is no alternate scene, teleport or trigger to enter the basement.
    const double x=CellarX, z=CellarZ;
    const Vec o{x,0,z};
    Mass(o-Up*.133,{4.0,35.2,.266},0x696161);
    Mass({x,0,-.199},{4.0,21.,.398},0x877160);
    for(double s:{-1.,1.})
    {
        const double y=s*10.50;
        Wall({x+1.99*s,-17.5,z},{x+1.99*s,17.5,z},.27,-z,0x774634);
        // Divider walls behind the stair solids. The mouth is open from the yard.
        Mass({x,s*17.6,z*.5},{4.04,.2,-z},0x563f37);
        Mass({x,y,-.328},{4.13,.33,.28},0x706355);
        const Vec top{x,s*17.50,0}, low{x,y,z}, w=North*1.87;
        for(int i=0;i<20;++i)
        {
            const Vec foot=top+(low-top)*((i+.5)/20.);
            main.Box(foot-Up*.189,{3.74,.352,.212},Tint(0x887363,rng.Range(.82,1.065)));
            main.Box(foot-Up*.1-East*(s*.151),{3.72,.04,.056},0xb59a73);
        }
        // Consistent winding on stairs in opposing directions.
        const Vec half=w*s;
        solid.Quad(low-half-Up*.049,low+half-Up*.049,top+half-Up*.049,top-half-Up*.049,0);
        for(double side:{-1.,1.})
        {
            const Vec edge=North*(side*1.76);
            Rail(top+edge,low+edge,.88);
            Wall({x+side*1.968,s*10.26,0},{x+side*1.968,s*17.55,0},.22,.54,0x94503a);
            Rail({x+side*1.968,s*10.21,.54},{x+side*1.968,s*17.47,.54},.55);
        }
        Mass({x,10.284*s,.376},{4.14,.402,.752},Brick);
        main.Box({x,10.284*s,.772},{4.3,.461,.125},Lintel);
        main.Box({x,10.504*s,.43},{1.945,.069,.514},0x305659);
        main.Lettering({x,10.548*s,.296},East*s,"-1",.3,Paper);
        main.Box({x,10.69*s,-1.069},{.985,.082,.346},Tar);
        glow.Box({x,10.744*s,-1.069},{.81,.036,.14},0xffcf72);
        lights.push_back({{x,11.15*s,-1.12},0xffb667,290.,4.});
        // Recesses in the passage sit outside the walking line.
        for(double t:{-1.,1.})
        {
            const Vec p=o+East*(5.9*t)+North*(1.577*s);
            main.Box(p+Up*.97,{.4,.38,1.94},0x86503f);
            solid.Box(p+Up*.97,{.4,.38,1.94},0);
            main.Box(p+Up*.27,{.58,.48,.54},0x67554d);
        }
        for (int j=0;j<2;++j)
        {
            const Vec a=o+North*(s*1.612)+Up*(1.32+j*.52);
            const Color c=s>0.?0x33666f:0x8c4a2e;
            main.Tube(a-East*9.11,a+East*9.11,.142,c,8);
            for(double v:{-9.06,-5.28,-2.,2.,5.28,9.06})
            {
                main.Tube(a+East*(v-.059),a+East*(v+.059),.184,0x3a4245,8);
                if (j==1 && std::abs(v)<3.)
                    main.Tube(a+East*(v+.21),a+East*(v+.32),.145,Brass,8);
            }
            for (double t:{-1.,1.})
            {
                const Vec b=a+East*(t*9.11);
                main.Tube(b,b+North*(s*.53),.141,c,8);
                main.Ellipsoid(b,{.159,.159,.159},c,8,4);
            }
        }
        const Vec valve=o+North*(s*1.333)+East*(s*2.62)+Up*1.311;
        main.Tube(valve,valve+North*(s*.295),.081,Iron,8);
        main.Hoop(valve,North,.215,.031,0xcb4226,10);
        for (int v=0;v<4;++v)
            main.Beam(valve,valve+Vec{0,.211*std::cos(v*Pi*.5),.211*std::sin(v*Pi*.5)},.027,.026,Rust);
        main.Tube(o+Vec{s*1.17,-10.5,2.62},o+Vec{s*1.17,10.5,2.62},.116,Metal,7);
        Crate(o+Vec{s*1.133,-s*4.066,0},1.07,1.281,1.055,.031);
        Drum(o+Vec{-s*1.29,s*7.55,0},Teal);
        Rubble(o+Vec{s*1.43,s*9.1,0},.667,.37,12);
    }
    for (double y:{-9.55,-5.9,0.,5.9,9.55})
    {
        Arch(o+East*y+Up*1.951,East,1.56,.664,.435,0x8e5036);
        for (double side:{-1.,1.})
        {
            const Vec post=o+East*y+North*(side*1.666);
            Mass(post+Up*.985,{.242,.438,1.97},0x854934);
            main.Box(post+Up*1.921,{.435,.542,.177},0x92775d);
        }
        main.Box(o+East*y+Up*2.772,{3.8,.442,.366},0x623c33);
        Lamp(o+East*y+Up*2.681,.116,y==0.?370.f:290.f,3.65f);
    }
    for(int i=-10;i<=10;++i)
    {
        const double y=i;
        main.Box({x-.438,y,z+.006},{.074,.987,.015},0x423f40);
        main.Box({x+.438,y,z+.006},{.074,.987,.015},0x423f40);
        main.Box({x,y+.495,z+.004},{3.68,.023,.012},0x554e4f);
    }
}
}
