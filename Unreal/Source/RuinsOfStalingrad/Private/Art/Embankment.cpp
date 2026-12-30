#include "Art/Works.h"

namespace Volga
{
namespace
{
// A working tug with its waterline below the quay. The repeating pieces
// stay on the scenery side of the river wall.
void Tug(Works& city,Vec p,double yaw,double scale)
{
    auto& r=city.rng;
    Mesh m;
    const Color hull=0x34464c,red=0x913e2d;
    for(int half:{-1,1})
    {
        const Vec a={7.21*half,0.,-.42},b={11.6*half,0.,1.922};
        for(double s:{-1.,1.})
        {
            const Vec d=a+East*(2.691*s);
            const Vec c=d+Up*2.128;
            m.Quad(d,a+North*(3.4*half),b,c,hull);
            m.Quad(c,b,a+North*(3.4*half),d,hull);
            m.Tri(c,b,a+Up*2.128,Wood);
            m.Tri(a+Up*2.128,b,c,Wood);
            m.Beam(c,b,.169,.183,red);
            m.Beam(c-Up*.46,b-Up*.498,.098,.088,Dust);
            m.Beam(c+Up*.84,b+Up*.84,.07,.071,Iron);
            for(int i=0;i<4;++i)
            {
                const Vec u=c+(b-c)*(.25*i);
                m.Beam(u,u+Up*.87,.055,.066,Iron);
            }
        }
    }
    m.Box({0.,0.,.655},{14.458,5.38,2.137},hull);
    m.Box({0.,0.,1.68},{14.53,5.54,.163},red);
    m.Box({0.,0.,1.247},{14.53,5.45,.103},Lintel);
    m.Box({0.,0.,1.785},{14.51,5.18,.101},0x726454);
    m.Box({-1.,0.,2.79},{9.141,3.83,2.124},0x9c9782);
    m.Box({-1.,0.,3.863},{9.48,4.189,.18},0x524e46);
    for(double s:{-1.,1.})
    {
        for(int i=0;i<9;++i)
        {
            const Vec port={i*.991-4.89,s*1.924,3.09};
            m.Tube(port,port+East*(.066*s),.321,Wood,10);
            m.Tube(port+East*(.057*s),port+East*(.073*s),.247,Tar,10);
            const Vec rail={i*1.794-7.17,s*2.618,1.82};
            m.Beam(rail,rail+Up*.82,.061,.06,Iron);
            if(i%2) m.Hoop(rail-Up*.47+East*.182*s,East,.408,.146,0x232326,9);
        }
        for(double z:{2.21,2.599}) m.Box({0,s*2.618,z},{14.39,.087,.076},Iron);
        m.Hoop({1.24,s*2.074,2.87},East,.472,.104,0xca572d,12);
    }
    m.Box({1.423,0.,4.966},{3.77,3.613,2.132},0xb6ab8e);
    for(int i=-2;i<=2;++i)
    {
        m.Box({3.331,i*.67,5.291},{.135,.551,.871},0x37454a);
        for(double s:{-1.,1.}) m.Box({i*.693+1.444,s*1.849,5.291},{.546,.127,.871},0x37454a);
    }
    m.Box({1.431,0.,6.167},{4.27,4.139,.24},hull);
    const Vec top={-3.98,0.,8.38};
    m.Tube({-3.17,0.,3.88},top,.902,Tar,12,.768);
    m.Tube(top+Vec{.22,0.,-1.23},top+Vec{.119,0.,-.68},.81,red,12);
    m.Tube(top+Vec{.064,0.,-.33},top,.832,Iron,12);
    const Vec mast={4.678,0.,0.};
    m.Tube(mast+Up*1.76,mast+Up*11.25,.13,Wood,6,.07);
    m.Box(mast+Up*9.71,{.08,4.32,.095},Wood);
    for(double s:{-1.,1.})
        m.Beam(mast+Up*10.931,{9.315,s*.947,1.968},.022,.022,Iron);
    for(int i=0;i<17;++i) m.Box({r.Range(-7.19,6.948),-2.722,r.Range(.34,1.076)},{.141,.067,.388},0x4b4241);
    m.Lettering({-2.949,-2.72,.552},East*-1.,"BOLGA",.485,Paper);
    city.distant.Append(m,p,yaw,scale);
    if(scale>.86) city.vents.push_back(p+RotateZ(top,yaw)*scale);
}
void QuayCrane(Works& yard,Vec p,double yaw)
{
    const Vec dir=Direction(yaw),r=dir.Right();
    const Color c=0x90623e;
    const auto pt=[=](double a,double b,double z){return p+dir*a+r*b+Up*z;};
    auto& m=yard.main;
    for(double s:{-1.,1.})
    {
        for(double t:{-1.,1.})
        {
            const Vec foot=pt(s*2.21,t*2.36,0.);
            yard.Mass(foot+Up*.493,{1.1,1.14,.986},StoneGrey,yaw);
            m.Beam(foot+Up*.79,pt(s*1.17,t*1.17,5.21),.537,.551,c);
            yard.solid.Beam(foot+Up*.79,pt(s*1.17,t*1.17,5.21),.564,.574,0);
            m.Beam(foot+Up*1.32,pt(s*2.14,t*2.29,4.92),.158,.164,Iron);
        }
        m.Beam(pt(-2.19,s*2.32,4.23),pt(2.19,s*2.32,4.23),.33,.37,c);
        m.Beam(pt(s*2.19,-2.32,4.21),pt(s*2.19,2.32,4.21),.273,.316,c);
    }
    m.Tube(p+Up*4.61,p+Up*5.472,2.38,Iron,12);
    m.Box(pt(-.51,0.,5.731),{7.554,5.012,.629},c,yaw);
    m.Box(pt(-1.467,0.,7.473),{4.78,4.08,3.127},0x774533,yaw);
    m.Box(pt(-1.466,0.,9.114),{5.041,4.43,.258},Iron,yaw);
    for(double s:{-1.,1.})
    {
        for(int i=0;i<4;++i)
            m.Box(pt(.176-i*1.117,s*2.073,8.049),{.875,.154,1.304},0x35464b,yaw);
        for(int i=0;i<3;++i) m.Box(pt(.991,s*(.314+.617*i),8.),{.166,.53,1.33},Iron,yaw);
        const Vec a=pt(1.71,s*1.75,6.09),b=pt(17.32,s*.775,17.77);
        yard.Truss(a,b,1.283,12,c);
        m.Beam(a,b,.214,.233,c);
        const Vec apex=pt(-1.74,s*.91,13.32);
        m.Beam(pt(.88,s*1.24,7.91),apex,.264,.264,c);
        m.Beam(pt(-3.68,s*1.24,8.31),apex,.254,.26,c);
        m.Beam(apex,b+Up*1.416,.069,.069,Iron);
        m.Beam(b,pt(17.32,s*.224,6.59),.053,.056,Iron);
    }
    m.Tube(pt(17.32,-.952,18.17),pt(17.32,.952,18.17),.628,Iron,9);
    m.Box(pt(17.32,0,6.42),{.513,.967,.838},Brass,yaw);
    m.Hoop(pt(17.32,0,5.681),r,.452,.112,Iron,9);
    for(double s:{-1.,1.}) m.Beam(pt(17.32,0,5.31),pt(17.32,s*1.932,3.927),.036,.041,Iron);
    m.Box(pt(17.32,0.,2.914),{2.025,4.21,2.147},0x6f4832,yaw);
    for(double y:{-1.88,-.74,.74,1.88})
        m.Box(pt(17.32,y,2.914),{2.09,.118,2.22},Metal,yaw);
}
}
void Works::BuildLanding()
{
    Precinct(0x6a655e,0x69473b,true);
    // The river is a single band of flat-shaded wave facets. The far bank
    // and the wakes are drawn into the horizon, never into shot collision.
    const Vec bank={29.6,0.,-1.21};
    distant.Box(bank+Vec{79.,0.,-.114},{160.,374.,.22},0x384f5b);
    for(int i=0;i<1624;++i)
    {
        const auto near=rng.Range(0.,1.);
        const Vec p=bank+Vec{.52+118.*near*near,rng.Range(-118.,118.),rng.Range(.004,.051)};
        const Vec u=East*rng.Range(.39,3.42)+North*rng.Range(-.54,.54);
        const Vec v=North*rng.Range(.1,.58);
        distant.Quad(p-u,p-v,p+u,p+v,Mix(0x334551,0x657e86,rng.Unit()));
    }
    for(int i=-18;i<18;++i)
    {
        const Vec f={148.,i*7.7,-.85};
        distant.Stone(f,{19.,14.,rng.Range(2.4,8.76)},0x595958,rng,7);
    }
    Tug(*this,{38.,-7.,-1.14},1.63,1.);
    Tug(*this,{76.,23.,-1.14},-1.131,.77);
    Tug(*this,{97.,-41.,-1.14},1.806,1.18);
    // Uprights and chain rail delineate the water. A vault cannot leave
    // the deck, even over a gap in the rope.
    for(int j=-12;j<12;++j)
    {
        const Vec a={29.7,j*3.76,0.},b=a+East*3.76;
        main.Box(a+East*1.88+Up*.16,{.593,3.748,.389},0x74695e);
        main.Tube(a,a+Up*1.17,.108,Iron,8);
        Cable(a+Up*1.018,b+Up*1.018,.316);
        if(j%3==0)
        {
            const Vec ring=a+Up*.798-North*.276;
            main.Hoop(ring,North,.423,.127,0xb95729,12);
            for(double s:{-1.,1.})
            {
                main.Box(ring+Up*(s*.421),{.192,.141,.184},Paper);
                main.Box(ring+East*(s*.421),{.192,.201,.141},Paper);
            }
        }
        if(j%4==2)
        {
            for(int k=0;k<3;++k) main.Hoop(a-North*1.251+Up*(.062+.104*k),Up,.43,.069,0x95785a,14);
        }
    }
    solid.Box({29.77,0.,1.71},{.457,92.,3.45},0);
    main.Box({30.012,0.,-.833},{.216,92.,1.626},0x393d3f);
    QuayCrane(*this,{20.,1.42,0.},.361);
    QuayCrane(*this,{22.64,-29.54,0.},-.17);
    for(double x:{17.16,22.87})
        main.Box({x,0.,.046},{.138,91.65,.101},Iron);
    for(double sign:{-1.,1.})
    {
        const Color paint=sign<0.?0x476369:0x79503f;
        const auto at=[&](double x,double y,double z=0.){return Vec{x,sign*y,z};};
        Lantern(at(15.,15.),.33);
        Lantern(at(-10.11,29.),.61,true);
        for(int j=0;j<4;++j)
        {
            const auto p=at(26.072,7.65+9.4*j);
            const double n=j%2?1.31:2.19;
            Crate(p,2.613,2.463,n,.14*sign);
            if(j%2) Crate(p+Up*n,1.764,2.023,1.326);
            if(j%2) Drum(p-North*1.946,paint);
            else Luggage(p+North*1.645,.13,3);
            Spool(at(13.08,6.41+j*9.27),.5*j,1.16);
        }
        // Two freight buildings run along the quay, one hit by a shell.
        const double o=sign<0.?1.71:-1.71;
        for(double s:{-1.,1.})
        {
            const double x=4.15+s*5.39+o;
            Wall(at(x,9.93),at(x,15.17),.389,4.24,paint);
            Broken(at(x,19.6),at(x,25.1),.413,2.346,5.17,paint);
            Crate(at(x-s*1.42,12.31),1.697,2.34,1.37,.104);
            for(int j=0;j<4;++j)
                Mass(at(x,9.827+j*5.13,2.714),{.432,.415,5.45},Iron);
            for(double y:{9.89,25.142})
                Wall(at(x,y),at(x-s*3.64,y),.461,3.973,paint);
        }
        for(int i=0;i<4;++i)
        {
            const Vec a=at(-1.24+o,9.827+i*5.13,5.32);
            Truss(a,a+North*10.78,.77,6,Iron);
            if(i!=3 && (i!=1 || sign>0.))
                main.Box(a+Vec{5.39,2.561*sign,.871},{11.56,5.096,.162},0x504940);
        }
        Lamp(at(4.15+o,14.962,5.21),.826,511.f,6.f);
        Barricade(at(4.1+o,19.32),.19*sign,4.37);
        Crate(at(8.3,31.15),2.11,4.513,1.566);
        Barricade(at(-14.96,32.8),-.2*sign,4.72);
        Crate(at(-13.427,7.51),2.33,1.55,1.841,.16*sign);
        Crate(at(-2.13,4.16),1.48,2.316,1.15,.051);
        Drum(at(-.75,3.64),paint);
        Rubble(at(-6.41,18.72),2.38,1.12,54);
        Tree(at(-9.18,19.55),1.629);
        Lantern(at(-11.37,7.1),Pi,false);
        Broken(at(-9.317,12.43),at(-4.863,12.43),.541,.712,1.557,Brick);
        // Deep warehouse with removable wall bays and a clear passage
        // along the back for players avoiding the quay.
        for(double x:{-29.74,-15.72})
        {
            for(double y:{6.68,17.42,28.19})
            {
                const Vec p=at(x,y,0);
                Mass(p+Up*3.718,{.773,.768,7.436},Brick);
                Wall(p-East*(2.42*sign),p+East*(2.41*sign),.58,3.24,Brick);
                Window(p+Up*3.24,North,4.793,1.739,.792,true);
            }
            Rubble(at(x,15.318),1.48,.751,29);
        }
        for(int j=0;j<3;++j)
        {
            const Vec a=at(-29.74,6.68+j*10.742,7.28);
            Truss(a,a+North*14.02,.913,8,Iron);
            if(j==2) break;
            for(int k=0;k<4;++k)
            {
                if((k+j)%4==0 && sign<0.) continue;
                main.Box(a+Vec{1.74+3.51*k,5.358*sign,1.052},{3.492,10.704,.207},0x4f5454);
            }
        }
        for(double x:{-28.,-18.})
            Wall(at(x-2.36,30.24),at(x+2.36,30.24),.63,6.03,Brick);
        for(int i=0;i<3;++i)
        {
            const Vec p=at(-24.7+(i%2)*5.,7.5+i*7.26);
            Crate(p,3.89,2.464,1.492,.037);
            Crate(p+Up*1.492,2.497,1.989,1.18,.122);
            Drum(p+North*2.36,paint);
        }
        Lamp(at(-22.48,17.4,7.24),1.842,791.f,8.f);
        Crate(at(-19.32,35.15),3.28,2.11,1.76);
        Tree(at(-28.03,38.62),1.436);
    }
    Cable({15.,-15.,5.427},{15.,15.,5.427},1.129);
    Barricade({9.75,2.316,0.},-.247,3.96);
    Spool({6.39,-3.642,0},.23,1.39);
    Crate({-27.43,-.79,0},2.61,4.73,1.89,.061);
    Drum({-24.36,1.39,0},Teal);
    Track({-10.14,-45.72,0},{-10.14,45.72,0});
}
}
