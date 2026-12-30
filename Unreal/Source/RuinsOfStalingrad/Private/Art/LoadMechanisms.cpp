#include "Art/Loadout.h"

namespace Volga::Gear
{
using namespace Volga::Play;
namespace
{
constexpr Color Dark=0x2a3036,Blue=0x465057,Cut=0x67717b;
}
Mesh Action(int gun)
{
    Mesh g;
    if(gun==Mosin || gun==Kar98)
    {
        const bool longRifle=gun==Mosin;
        const Vec root={longRifle?.166:.158,0.,.0};
        if(longRifle)g.Append(Bolt(),root);
        else
        {
            g.Tube(root-North*.044,root+North*.162,.021,0x596574,10);
            g.Tube(root-North*.08,root-North*.026,.024,Dark,9);
            g.Tube(root-North*.081,root-North*.108,.014,Cut,9);
            g.Box(root+Vec{-.061,0.,.019},{.029,.018,.019},Blue);
            g.Tube(root+East*.012,root+Vec{-.011,.048,.003},.009,Cut,8);
            g.Tube(root+Vec{-.011,.048,.003},root+Vec{-.031,.064,-.046},.009,Blue,8);
            g.Ellipsoid(root+Vec{-.031,.064,-.046},{.016,.016,.017},0x485462,9,5);
        }
    }
    else if(gun>=Walther)
    {
        const bool thick=gun==Tokarev;
        g.Block({thick?.204:.161,0.,.003},{thick?.216:.122,.042,.038},.008,Blue);
        g.Block({.111,0.,.008},{.038,.043,.02},.004,Dark);
        g.Box({.208,0.,.021},{.084,.021,.003},Dark);
        for(double s:{-1.,1.})
        {
            for(int k=0;k<7;++k)
                g.Box({.114+k*.0061,s*.0216,.004},{.003,.0021,.026},Dark);
            g.Tube({.178,s*.021,-.006},{.178,s*.023,-.006},.004,Dark,7);
        }
        g.Box({.198,.021,.011},{.042,.004,.015},Cut);
        g.Box({.153,-.025,-.009},{.034,.01,.008},Dark);
    }
    else
    {
        const double s=gun==MP40?-1.:1.;
        const Vec at{gun==MP40?.295:.311,.019*s,gun<2?.009:.0};
        g.Tube(at,at+East*(s*.047),.008,Cut,7);
        g.Tube(at+East*(s*.025),at+East*(s*.046),.014,Dark,8);
        g.Block(at+East*(s*.01),{.052,.01,.019},.004,0x5d6568);
    }
    return g;
}
Mesh Magazine(int gun,bool player)
{
    Mesh g;
    if(gun==Mosin||gun==Kar98)
    {
        if(player)g.Append(Clip(),{.261,0.,.031});
        return g;
    }
    const double x=Models[gun].feed;
    if(gun==MP40)
    {
        g.Block({x,0.,-.166},{.047,.029,.193},.004,Blue);
        for(double s:{-1.,1.})
        {
            g.Box({x-.008,.0148*s,-.167},{.005,.002,.168},Dark);
            g.Box({x+.013,.0148*s,-.167},{.005,.002,.168},Cut);
        }
        g.Block({x,0.,-.26},{.055,.034,.012},.004,Dark);
    }
    else if(gun==Shpagin)
    {
        const Vec a={x-.033,0.,-.134};
        g.Tube(a,a+North*.074,.099,Dark,16);
        for(double t:{0.,.063})g.Tube(a+North*t,a+North*(t+.011),.103,Blue,16);
        g.Tube(a-North*.004,a,.087,Blue,16);
        g.Hoop(a-North*.005,North,.058,.006,Dark,12);
        g.Hoop(a-North*.005,North,.023,.004,Dark,12);
        for(int k=0;k<5;++k)
        {
            const Vec d=East*std::sin(k*1.2566)+Up*std::cos(k*1.2566);
            g.Beam(a+d*.037-North*.004,a+d*.083-North*.004,.009,.004,Cut);
        }
        g.Block({x,0.,-.033},{.044,.034,.046},.005,Blue);
    }
    else if(gun==MG34)
    {
        const Vec p={x-.043,-.122,-.037};
        g.Tube(p,p+North*.113,.083,0x494e3e,14);
        g.Tube(p-North*.005,p+North*.004,.085,Dark,14);
        g.Tube(p-North*.006,p,.074,0x575e48,14);
        g.Hoop(p-North*.007,North,.052,.006,0x353a31,14);
        g.Tube(p-North*.016,p,.017,Dark,8);
        g.Block({x,-.069,.018},{.109,.061,.026},.005,Blue);
        for(int k=0;k<5;++k)
        {
            const Vec a={x-.033,-.049-k*.012,.028+.006*std::sin(Pi*.25*k)};
            g.Tube(a,a+North*.061,.006,0xb69052,7);
            g.Tube(a+North*.061,a+North*.078,.0057,0xb06b48,7,.001);
            g.Box(a+North*.014,{.015,.012,.014},Dark);
        }
    }
    else if(gun==Degtyaryov)
    {
        const auto p=Vec{x,0.,.04};
        g.Tube(p,p+Up*.034,.154,Blue,24,.151);
        g.Tube(p+Up*.017,p+Up*.022,.156,Dark,24);
        g.Tube(p+Up*.034,p+Up*.041,.07,Dark,18);
        g.Tube(p+Up*.041,p+Up*.045,.018,Cut,10);
        for(int j=0;j<21;++j)
        {
            const auto d=Direction(Pi*2.*j/21);
            g.Beam(p+d*.081+Up*.034,p+d*.138+Up*.034,.007,.004,Cut);
            g.Box(p+d*.151+Up*.026,{.007,.012,.018},Dark,d.Heading());
        }
    }
    else
    {
        g.Block({x-.015,0.,-.086},{.042,.021,.115},.004,Blue);
        g.Block({x-.015,0.,-.144},{.049,.032,.011},.004,Dark);
    }
    return g;
}
Mesh FieldGlass(int team)
{
    Mesh g;
    // A folded support chart and a brass field compass.
    const Color cover=team?0x646039:0x4a5e54;
    g.Block({.039,0.,0.},{.369,.265,.024},.008,0x4c362a);
    g.Box({.038,.0,.014},{.353,.25,.005},0xd6c19a);
    for(int i=0;i<9;++i)g.Box({-.117+i*.039,.0,.017},{.0012,.241,.001},0x9e916d);
    for(int i=0;i<6;++i)g.Box({.04,-.099+i*.039,.017},{.347,.0012,.001},0x9e916d);
    for(int j=0;j<10;++j)g.Box({-.108+.017*(j%3)+.072*(j%5),j<5?-.046:.052,.018},
        {.023+.002*(j%4),.053,.002},0x796956);
    g.Beam({-.109,-.093,.019},{.196,.096,.019},.004,.002,0x9c3627);
    const Vec p={-.054,.073,.02};
    g.Tube(p,p+Up*.021,.055,Brass,16);
    g.Tube(p+Up*.021,p+Up*.024,.046,Dark,16);
    for(int j=0;j<16;++j)
    {
        const double a=j*Pi/8.;
        g.Box(p+Direction(a)*.039+Up*.025,{j%4?.006:.011,.002,.0015},Paper,a);
    }
    g.Beam(p+Up*.027,p+Vec{.027,.017,.007}+Up*.021,.007,.004,0xb84628);
    g.Beam(p+Up*.027,p-Vec{.026,.017,0.}+Up*.027,.007,.004,Paper);
    g.Tube({-.325,-.207,-.243},{-.046,-.141,-.027},.084,cover,8,.065);
    g.Ellipsoid({-.041,-.132,-.019},{.069,.043,.066},0xba8059,8,5);
    g.Tube({-.031,-.146,.002},{.012,-.101,.029},.02,0xcb9067,7,.016);
    return g;
}
}
