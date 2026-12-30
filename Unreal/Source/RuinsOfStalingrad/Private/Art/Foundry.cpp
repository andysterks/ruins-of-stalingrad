#include "Art/Works.h"

namespace Volga
{
void Works::BuildFoundry()
{
    // A second production line beyond the cellar. The original eastern
    // workshop stays in place and all four new crossings meet the rail yard.
    Mass({-38.5,0.,-.184},{31.,68.,.36},0x625d58);
    Wall({-53.96,-34.,0.},{-53.96,34.,0.},.68,4.57,Brick);
    for(double s:{-1.,1.})
    {
        Wall({-54.,34.*s,0},{-23.,34.*s,0},.65,2.84,Burnt);
        Broken({-54.,34.*s,2.84},{-36.,34.*s,2.84},.567,4.35,.64,Brick);
        Wall({-53.9,22.8*s,0},{-47.,22.8*s,0},.66,4.1,Brick);
        Broken({-53.9,22.8*s,4.1},{-47.,22.8*s,4.1},.62,3.62,.89,Burnt);
        Wall({-41.,22.8*s,0},{-34.8,22.8*s,0},.64,2.8,Brick);
        Broken({-41.,22.8*s,2.8},{-34.8,22.8*s,2.8},.6,.21,4.58,Brick);
        Crate({-36.7,s*25.6,0},2.11,1.51,1.56,.12*s);
        Spool({-38.6,s*26.11,0},s*.3,1.12);
        Drum({-36.82,s*24.27,0},Teal);
        Rubble({-48.3,s*23.,0},1.78,.78,31);
        Barricade({-44.75,s*28.,0},s*.24,5.2);
        Lantern({-33.9,s*18.65,0},-.16*s);
        Tree({-50.64,s*30.6,0},1.364);
        for(int i=0;i<3;++i)
        {
            const Vec a={-34.2,s*(8.7+i*5.06),0.};
            Wall(a,a+East*(3.22*s),.61,1.04+i*.21,Burnt);
            Rubble(a,1.14,.66);
        }
    }
    // Second-floor transfer walk with more than one way up. The two ends
    // open onto the stair landings and overlook the furnace doors.
    const double z=3.66;
    Mass({-36.71,0.,z-.116},{2.26,26.,.232},0x4b5053);
    for(double s:{-1.,1.})
    {
        Stair({-36.71,19.6*s,0.},East*(-s),z,6.6,2.18);
        Rail({-36.71+1.085*s,-12.94,z},{-36.71+1.085*s,12.94,z},1.04);
        Crate({-36.8,6.91*s,z},.917,1.34,1.09);
    }
    for(int i=-3;i<=3;++i)
    {
        const double y=i*7.25;
        const Vec a={-53.46,y,9.87},b={-34.48,y,9.87};
        Truss(a,b,1.61,10,Iron);
        for(Vec p:{a,b})
        {
            Mass(p-Up*4.866,{.495,.501,10.11},Iron);
            main.Box(p-Up*9.173,{.812,.89,1.364},Burnt);
            main.Box(p-Up*8.41,{.937,.961,.171},StoneGrey);
            main.Beam(p-Up*2.51,p+North*(p.x<-45.?2.63:-2.63),.21,.29,Metal);
            for(double shift:{-.224,.224}) main.Box(p+East*shift-Up*4.94,{.618,.079,9.726},0x3f464a);
        }
        if(i<3)
        {
            for(int j=0;j<7;++j)
            {
                if((i==0 && j>=3) || (i==-3 && j<4) || ((j*2+i+3)%9==8)) continue;
                const Vec p=a+Vec{1.33+2.71*j,3.624,1.742};
                main.Box(p,{2.687,7.206,.155},Tint(0x494b4a,rng.Range(.85,1.12)));
            }
            const Vec p={-53.91,y+3.625,4.57};
            Window(p,North,6.38,3.5,1.18,true);
            main.Box(p+Up*5.21,{.701,7.232,.38},Burnt);
        }
        if(i%2)
        {
            Lamp(a+North*10.43,1.87,872.f,10.f);
            Mass({-36.68,y*.5,1.77},{.275,.291,3.54},Iron);
        }
    }
    for(double x:{-48.8,-38.47})
    {
        main.Box({x,0.,9.34},{.31,43.69,.676},0x6e4d34);
        main.Box({x,0.,9.673},{.473,43.74,.136},Iron);
    }
    Truss({-48.99,-2.37,8.01},{-38.26,-2.37,8.01},.87,8,Brass);
    for(double y:{-2.7,-2.04})
    {
        main.Tube({-41.36,y,8.23},{-41.36,y,5.35},.043,Tar,6);
        main.Tube({-41.36,y,5.33},{-41.36,y,3.79},.061,Iron,6);
    }
    main.Tube({-41.36,-2.37,3.36},{-41.36,-2.37,4.89},.85,0x4d4341,11,1.15);
    main.Tube({-41.36,-2.37,4.831},{-41.36,-2.37,4.983},1.19,Iron,11);
    main.Tube({-41.36,-2.37,4.985},{-41.36,-2.37,4.99},1.03,Tar,11);
    // Three reheat furnaces. Only the center fire still holds heat.
    for(int i=-1;i<=1;++i)
    {
        const Vec f={-46.86,8.66*i,0.};
        Mass(f+Vec{-1.52,0,2.79},{3.13,6.62,5.58},Burnt);
        for(double s:{-1.,1.})
        {
            const Vec pier=f+East*(2.54*s);
            main.Box(pier+Up*2.72,{.564,1.18,5.44},Brick);
            main.Box(pier+Up*1.36,{.68,1.43,.235},Metal);
            main.Box(pier+Up*4.74,{.726,1.32,.29},Iron);
            main.Tube(pier+North*.43+Up*.14,pier+North*.43+Up*5.81,.195,0x494241,9);
            main.Box(pier+Up*5.67,{1.06,1.71,.38},Lintel);
        }
        Arch(f+Up*2.59,North,1.86,1.41,.59,0x985444);
        main.Box(f+Up*5.55,{.89,6.98,.489},Iron);
        main.Box(f+Vec{.14,0,4.82},{.117,2.56,.814},0x312e2b);
        main.Lettering(f+Vec{.217,0,4.562},North,i<0?"03":i?"05":"04",.523,Paper);
        main.Box(f+Vec{.072,0,1.45},{.052,3.59,2.74},0x211f20);
        for(int j=-5;j<=5;++j)
            main.Box(f+Vec{.145,.331*j,2.11},{.093,.314,1.47},Tint(0x413b3a,rng.Range(.76,1.12)));
        for(double h:{1.42,2.59}) main.Box(f+Vec{.183,0,h},{.12,3.491,.107},Iron);
        if(i==0)
        {
            glow.Box(f+Vec{.119,0,.694},{.046,3.44,1.197},0xc7501a);
            for(int j=0;j<47;++j)
                glow.Stone(f+Vec{.22,rng.Range(-1.68,1.68),.43},{.32,.34,rng.Range(.36,.851)},Mix(0xd95016,0xffb54e,rng.Unit()),rng,6);
            lights.push_back({f+Vec{1.12,0.,1.43},0xff6523,1185.f,6.f});
        }
        else Barricade(f+North*2.21,-Pi*.5,3.74);
        for(int j=-1;j<=1;++j)
        {
            const Vec top=f+Vec{-1.51,j*1.78,5.38};
            main.Tube(top,top+Up*4.43,.527,0x4e4138,12,.431);
            for(int n=1;n<=4;++n) main.Tube(top+Up*n,top+Up*(n+.119),.562,Iron,12);
        }
        Rubble(f+Vec{.73,2.88,0},1.12,.73,23);
    }
    for(int i=-2;i<=2;++i)
    {
        const double y=i*7.97;
        if(i!=0)
        {
            // Stock rails and iron blooms give partial cover between bays.
            Mass({-40.4,y,.51},{1.35,4.45,1.02},0x4c4140);
            for(int j=-3;j<=3;++j)
                main.Tube({-41.28,y+j*.61,1.061},{-39.54,y+j*.61,1.061},.161,Metal,8);
            if(i%2) main.Box({-40.42,y-.38,1.324},{1.14,3.07,.214},0x633c32);
        }
        Crate({-31.47,y,.0},1.582,2.108,i==0?1.561:1.07,.11);
        if(i%2) Crate({-31.51,y,1.07},1.37,1.574,.837,.07);
        if(i!=0) Drum({-29.93,y+.252,0},i>0?Teal:Rust);
    }
    for(double s:{-1.,1.})
    {
        Mass({-25.2,s*13.2,.62},{1.89,3.73,1.24},0x483f3d);
        for(int i=-2;i<=2;++i)
            main.Tube({-25.9,s*13.2+.669*i,1.32},{-24.57,s*13.2+.669*i,1.32},.353,Rust,8);
        Barricade({-28.117,s*5.744,0.},.03*s,2.58);
        Cable({-33.9,s*18.65,5.32},{-34.48,0.,7.96},2.016);
        Spool({-45.77,s*16.52,0.},.13,1.24);
        Crate({-44.33,s*16.56,0.},1.36,2.11,1.12,-.18);
    }
}
}
