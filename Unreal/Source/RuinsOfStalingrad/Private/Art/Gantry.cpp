#include "Art/Works.h"

namespace Volga
{
void Works::BuildGantry()
{
    // Freestanding overhead travelling crane, visible from all entrances.
    const double track=4.3, bridge=-2.75;
    for (double s:{-1.,1.})
    {
        const double y=track*s;
        for(double x:{-6.58,4.83})
        {
            const Vec p{x,y,0};
            Mass(p+Up*2.885,{.84,.82,5.77},Brick);
            Mass(p+Up*.37,{1.07,1.06,.74},0x806f61);
            main.Box(p+Up*.758,{1.12,1.1,.121},Lintel);
            main.Box(p+Up*5.27,{1.08,1.12,.35},Lintel);
            main.Box(p+Up*5.67,{.97,1.03,.224},Iron);
            for(int i=0;i<22;++i)
            {
                if (rng.Unit()<.62)
                {
                    const Vec q=p+Up*(.94+i*.19);
                    main.Box(q+East*(rng.Range(-.17,.17)),{.86,.39,.16},Tint(Brick,rng.Range(.82,1.11)));
                    if (i%2) main.Box(q+North*.17,{.42,.84,.16},Tint(Brick,rng.Range(.72,1.1)));
                }
            }
            Rubble(p,.92,.62,18);
        }
        main.Box({-.43,y,6.028},{15.35,.25,.61},0x623f33);
        for(double z:{5.75,6.33}) main.Box({-.43,y,z},{15.45,.58,.113},Iron);
        for(double x:{-8.,-5.9,-3.8,-1.7,.4,2.5,4.6,6.7})
            main.Box({x,y,6.03},{.08,.464,.61},0x654537);
        main.Box({bridge,y,6.5},{2.,.66,.41},Brass);
        for (double x:{bridge-.7,bridge+.7}) main.Tube({x,y-.36,6.54},{x,y+.36,6.54},.211,Iron,8);
    }
    main.Box({bridge,0.,6.15},{.67,8.43,.813},Gold);
    for(double z:{5.75,6.56}) main.Box({bridge,0.,z},{1.15,8.78,.089},Brass);
    for (double y=-3.8;y<4.2;y+=1.25)
    {
        main.Box({bridge-.392,y,6.15},{.143,.09,.78},0xa76221);
        main.Beam({bridge-.5,y,6.59},{bridge-.5,y,7.31},.045,.055,Gold);
    }
    for(double z:{6.99,7.31}) main.Box({bridge-.5,0.,z},{.046,8.65,.055},Gold);
    main.Lettering({bridge-.349,-1.839,5.985},-1.*North,"5T",.34,0x403431);
    main.Tube({bridge,-.85,6.93},{bridge,.52,6.93},.32,Tar,10);
    for(int j=0;j<13;j++) main.Hoop({bridge,-.78+j*.1,6.93},East,.331,.034,0x464542,10);
    for(double y:{-.91,.58}) main.Block({bridge,y,6.82},{.89,.127,.79},.061,Brass);
    // Offset glazed cab with oversailing roof and exterior ladder.
    const Vec cab={bridge,2.89,5.53};
    main.Block(cab,{1.12,1.49,1.63},.12,0xd88824);
    main.Box(cab+Up*.87,{1.49,1.78,.117},Gold);
    for(double s:{-1.,1.})
    {
        main.Box(cab+Vec{-.576,.312*s,.243},{.046,.514,.749},0x304352);
        main.Box(cab+Vec{0,.751*s,.243},{.91,.05,.749},0x364655);
        main.Box(cab+Vec{-.597,.312*s,.246},{.034,.525,.044},Brass);
    }
    main.Box(cab-Up*.795,{1.3,1.67,.144},0x744528);
    for (double y:{1.54,2.02}) main.Box({bridge-.71,y,6.44},{.073,.066,2.2},Gold);
    for (int j=0;j<8;j++) main.Box({bridge-.714,1.78,5.43+.275*j},{.06,.5,.06},Gold);
    // Two distinct falls of chain, a sheave and a forged J hook.
    for (double s:{-1.,1.})
    {
        for (int j=0;j<15;++j)
        {
            const Vec p{bridge,.158*s,5.65-.175*j};
            const Vec a=(j%2?North:East)*.057;
            for (double sign:{-1.,1.})
            {
                hoist.Beam(p+a*sign-Up*.08,p+a*sign+Up*.08,.044,.048,Tar);
                hoist.Beam(p-a+Up*(.083*sign),p+a+Up*(.083*sign),.044,.055,Tar);
            }
        }
    }
    const Vec pulley{bridge,0,3.096};
    hoist.Tube(pulley-North*.126,pulley+North*.126,.223,Iron,10);
    hoist.Tube(pulley-North*.143,pulley+North*.143,.097,Brass,8);
    const Vec points[]={{0.,0.,-.15},{0.,0.,-.304},{0.,-.15,-.433},{0.,-.153,-.615},
        {0.,-.019,-.722},{0.,.133,-.67},{0.,.196,-.54}};
    for(int i=0;i<6;++i)
    {
        hoist.Tube(pulley+points[i],pulley+points[i+1],i==5?.051:.075,Tar,7,i==5?.012:.077);
        if(i<5) hoist.Ellipsoid(pulley+points[i+1],{.077,.077,.077},Tar,7,3);
    }

    // The last live task lamp picks out the bench beneath the broken roof.
    Lamp({-2.799,-2.172,5.72},2.27,610,4.84f);
    // Workbench and a field set left on the desk. No interactions or objective.
    const Vec p={-3.19,0,0};
    for (double x:{-.411,.411}) for(double y:{-1.161,1.161})
        main.Box(p+Vec{x,y,.457},{.11,.121,.914},0x714731);
    main.Box(p+Up*.787,{.928,2.34,.146},0x78422d);
    for(int i=-1;i<2;++i) main.Box(p+Vec{i*.353,0.,.923},{.347,2.64,.104},Tint(Wood,1.+i*.1));
    solid.Box(p+Up*.489,{1.,2.58,.978},0);
    main.Box(p+Vec{-.834,-.21,.449},{.344,1.31,.11},Wood);
    for(double sign:{-1.,1.}) main.Box(p+Vec{-.834,-.21+.511*sign,.223},{.25,.11,.446},0x6e4731);
    solid.Box(p+Vec{-.834,-.21,.246},{.323,1.3,.492},0);
    const Vec set=p+Vec{-.039,.652,1.175};
    main.Block(set,{.424,.66,.399},.057,0x50533b);
    main.Box(set-North*.218,{.021,.577,.299},0x303b33);
    for(int i=-1;i<=1;++i)
    {
        const Vec dial=set+East*(i*.16)-Up*.07;
        main.Tube(dial-North*.219,dial-North*.28,.047,i?Iron:Brass,8);
    }
    main.Box(set+Vec{-.234,-.12,.061},{.01,.194,.084},0xd8a666);
    for(int i=0;i<6;i++) main.Box(set+Vec{-.236,.023+i*.039,.057},{.015,.017,.097},Tar);
    main.Beam(set+East*.22,set+Vec{.093,.24,1.19},.019,.019,Tar);
    for (int i=0;i<4;++i) main.Box(p+Vec{rng.Range(-.22,.1),rng.Range(-.89,-.26),.978+i*.004},
        {.39,.28,.004},Tint(Paper,1.-i*.04),rng.Range(-1.,1.));
    main.Tube(p+Vec{-.21,.097,.979},p+Vec{-.21,.097,1.109},.058,Metal,8);
    solid.Box(set,{.415,.66,.398},0);
}

void Works::Machine(Vec p,double yaw,bool drill)
{
    Mesh g;
    const Color blue=drill?0x44726e:0x3d7083;
    const auto wheel=[&](Vec hub, double size)
    {
        g.Tube(hub-North*.085,hub+North*.13,.048,Metal,8);
        g.Hoop(hub,North,size,.023,0x343639);
        for(int i=0;i<3;++i)
        {
            const double a=i*Pi*2./3;
            g.Beam(hub,hub+Vec{0,std::cos(a)*size,std::sin(a)*size},.025,.025,Metal);
        }
        g.Tube(hub+East*size,hub+East*size-North*.117,.032,Brass,7);
    };
    if(drill)
    {
        g.Block({0,0,.119},{1.29,1.14,.238},.067,Iron);
        g.Tube({.18,0,.23},{.18,0,2.75},.242,blue,9);
        g.Block({.091,0,.49},{.92,.847,.591},.105,blue);
        g.Block({-.242,0,1.012},{1.2,.918,.147},.042,Metal);
        g.Block({-.176,0,2.534},{1.45,.762,.82},.13,blue);
        g.Tube({-.547,0,2.14},{-.547,0,1.817},.123,Metal,8);
        g.Tube({-.547,0,1.82},{-.547,0,1.405},.045,Tar,6);
        g.Tube({.36,0,2.72},{.36,0,3.126},.295,Iron,8);
        wheel({-.976,0,2.48},.21);
        solid.Box(p+Up*1.52,{1.26,1.06,3.04},0,yaw);
    }
    else
    {
        g.Block({0,0,1.03},{3.705,.878,.388},.083,blue,Pi*.5);
        for(double s:{-1.,1.})
        {
            g.Block({0.,s*1.32,.12},{1.063,.889,.236},.05,Iron);
            g.Block({0.,s*1.32,.578},{.942,.771,.91},.089,blue);
            g.Box({-.48,s*1.32,.587},{.048,.53,.565},Tint(blue,.75));
            g.Box({0.,s*1.32,.932},{1.027,.884,.162},Metal);
            g.Box({s*.279,0,1.257},{.117,3.48,.084},Metal);
        }
        g.Block({0.,-1.358,1.542},{1.013,.983,1.013},.113,blue);
        g.Tube({0.,-1.53,1.62},{0.,-.76,1.62},.39,Metal,10);
        g.Tube({0.,-.77,1.62},{0.,-.59,1.62},.253,Iron,10);
        g.Tube({0.,-.61,1.62},{0.,1.21,1.62},.11,0xb7aca1,9);
        g.Block({0.,1.408,1.457},{.74,.528,.647},.096,Tint(blue,.92));
        g.Tube({0.,1.24,1.62},{0.,1.01,1.62},.138,Tar,8);
        g.Tube({-.491,-1.099,.863},{-.491,1.37,.863},.041,Brass,7);
        g.Block({-.125,.219,1.171},{1.175,.688,.246},.039,Iron);
        g.Block({-.65,.249,1.04},{.211,.658,.5},.046,blue);
        g.Box({-.216,.209,1.441},{.266,.333,.397},Iron);
        wheel({-.853,.23,1.01},.209);
        wheel({-.569,-1.446,1.586},.157);
        for(int j=0;j<5;++j) g.Box({-.513,-1.126,1.354+j*.066},{.016,.272,.024},Tar);
        solid.Box(p+Up*.63,{1.047,3.638,1.26},0,yaw);
        solid.Box(p+RotateZ({0,-1.34,1.62},yaw),{1.02,1.,.79},0,yaw);
    }
    main.Append(g,p,yaw);
}
}
