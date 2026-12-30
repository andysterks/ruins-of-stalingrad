#include "Art/Works.h"

namespace Volga
{
void Works::BuildWings()
{
    for (double side:{-1.,1.})
    {
        const double y=side*28.;
        const auto brick=side>0.?0x885346:0x9c5136;
        Mass({1.25,y,-.161},{18.5,12.,.322},side>0.?0x756f68:0xa38467);
        // Two shorter cross streets return to the rail apron.
        for(double s:{-1.,1.})
        {
            Wall({-8.,y+1.82*s,0},{-8.,y+6.*s,0},.64,4.94,brick);
            main.Box({-8.,y+1.97*s,2.386},{.78,.32,4.772},0x804735);
        }
        main.Box({-8.,y,3.62},{.796,4.46,.43},Lintel);
        solid.Box({-8.,y,3.62},{.796,4.46,.43},0);
        main.Box({-8.,y,4.37},{.68,3.68,1.081},brick);
        main.Box({-8.382,y,4.37},{.139,3.18,.779},0x394848);
        main.Lettering({-8.465,y,4.131},North*-1.,side>0.?"02":"01",.506,Paper);
        main.Box({-8.,y,4.97},{.762,12.15,.224},0xa98265);
        if(side<0.) Broken({-8.,y-5.9,5.09},{-8.,y+2.7,5.09},.62,3.5,.28,brick);
        Wall({-8.,34.*side,0},{10.5,34.*side,0},.64,2.49,brick);
        Broken({-8.,34.*side,2.49},{-.45,34.*side,2.49},.58,3.92,.01,brick);
        Broken({-.45,34.*side,2.49},{10.5,34.*side,2.49},.61,.01,5.1,brick);
        Wall({HallBack,y-6.,0},{HallBack,y+6.,0},.61,2.66,brick);
        for (int j=-1;j<2;++j)
        {
            const double a=y+j*4.;
            Window({HallBack,a,2.66},North*-1.,3.12,2.16,.91,true);
            for(double s:{-1.,1.}) main.Box({HallBack,a+s*1.78,4.549},{.64,.44,3.79},brick);
        }
        main.Box({HallBack,y,6.273},{.87,12.068,.471},Lintel);
        const double roof=side>0.?6.05:4.875;
        for (double u:{-6.73,-1.39,4.55,9.84})
        {
            main.Box({u,y,roof},{.226,12.,.343},Iron);
            for(double s:{-1.,1.})
            {
                if(std::abs(y+s*5.64)>33.5) Mass({u,y+s*5.64,roof*.5},{.33,.337,roof},Iron);
                main.Beam({u,y+s*5.64,roof-1.72},{u,y+s*3.54,roof-.121},.22,.17,Iron);
            }
        }
        Lamp({-1.39,y,roof},1.19,550,6.2f);
        if(side>0.)
        {
            for (int j=0;j<10;++j) main.Box({7.22,22.61+1.2*j,6.26},{5.34,1.175,.14},0x595555);
            for (double q:{-1.,1.})
            {
                const Vec p{2.27,28.+2.866*q,0.};
                solid.Tube(p,p+Up*4.38,1.454,0,12);
                main.Tube(p,p+Up*.39,1.59,StoneGrey,12);
                main.Tube(p+Up*.381,p+Up*4.04,1.451,Teal,12);
                main.Tube(p+Up*4.04,p+Up*4.55,1.451,0x497580,12,.61);
                main.Tube(p+Up*4.55,p+Up*4.74,.577,Metal,12);
                for(double h:{.45,1.22,3.14,4.03})
                    main.Tube(p+Up*(h-.079),p+Up*(h+.079),1.507,h==3.14?Brass:Iron,12);
                main.Tube(p+Up*4.74,p+Up*5.41,.252,0x963c29,8);
                main.Ellipsoid(p+Up*5.41,{.277,.277,.277},Rust,8,4);
                main.Box(p+Vec{-1.463,0.,2.141},{.114,1.304,.976},0x325661);
                main.Lettering(p+Vec{-1.535,0.,1.865},North*-1.,q<0.?"04":"05",.54,Paper);
                const Vec valve=p+Vec{-1.764,.012,.944};
                main.Tube(valve,valve+North*.42,.142,Iron,8);
                main.Hoop(valve,North,.278,.04,0xcd5734,10);
                for(int j=0;j<4;++j) main.Beam(valve,valve+Vec{.0,.282*std::sin(j*Pi*.5),.282*std::cos(j*Pi*.5)},.035,.04,Rust);
            }
            main.Tube({2.27,25.134,5.41},{2.27,30.866,5.41},.25,Rust,8);
            for(double z:{1.252,1.917,2.596})
            {
                main.Tube({9.836,22.,z},{9.836,33.66,z},.246,0x426367,9);
                for(double t:{22.62,25.5,28.5,32.06}) main.Tube({9.836,t,z},{9.836,t+.16,z},.298,Iron,9);
            }
            for(int j=0;j<3;++j) Drum({-5.1+.79*j,32.,0},j==2?Gold:Rust);
            Rubble({6.01,32.822,0},1.234,.924);
            Spool({-4.785,24.117,0},.51);
        }
        else
        {
            // Shattered foreman's office. A way through both long walls.
            for (double x:{-2.,4.91})
            {
                Wall({x,-33.77,0},{x,-30.66,0},.31,3.55,0xb09778);
                Wall({x,-28.64,0},{x,-25.31,0},.31,1.14,0xb09778);
                Wall({x,-24.886,0},{x,-24.4,0},.31,3.55,0xb09778);
                main.Box({x,-26.74,2.274},{.182,.094,2.279},0x684a36);
                main.Box({x,-26.741,1.12},{.498,3.812,.102},Wood);
                Mass({x,-27.567,3.222},{.334,6.32,.661},0xb69c7e);
                main.Box({x,-28.81,1.497},{.391,.195,2.994},Wood);
                solid.Box({x,-28.81,1.497},{.24,.2,2.994},0);
                main.Box({x,-25.13,1.497},{.29,.487,2.994},Wood);
                solid.Box({x,-25.13,1.497},{.29,.487,2.994},0);
            }
            Wall({-2.,-24.512,0},{1.052,-24.512,0},.336,3.55,0xb09778);
            Wall({3.32,-24.512,0},{4.91,-24.512,0},.336,3.55,0xb09778);
            for(int j=0;j<15;++j)
                main.Box({1.456,-33.45+.611*j,3.601},{6.99,.595,.154},Tint(0x524038,rng.Range(.81,1.13)));
            solid.Box({1.456,-29.02,3.601},{6.99,9.232,.154},0);
            Lamp({1.496,-28.79,3.55},.662,411.,4.14f);
            for(int i=0;i<4;++i)
            {
                const Vec p={-.598+i*.726,-33.251,0};
                Mass(p+Up*.98,{.717,.696,1.96},0x3f5755);
                main.Box(p+Vec{0,.348,.998},{.649,.045,1.811},0x4f6964);
                for(int j=0;j<5;j++) main.Box(p+Vec{0,.385,1.551+.051*j},{.317,.036,.025},Tar);
                main.Box(p+Vec{.213,.394,1.135},{.051,.052,.175},Brass);
            }
            Crate({-.116,-26.441,0},1.481,1.103,1.081,.19);
            Crate({-.306,-26.4,1.081},.763,.819,.629,.07);
            Spool({7.731,-26.934,0},1.12);
            Rubble({-5.955,-31.922,0},1.695,1.2,33);
            Crate({-5.587,-25.36,0},1.322,1.58,.934,.12);
        }
    }
}
}
