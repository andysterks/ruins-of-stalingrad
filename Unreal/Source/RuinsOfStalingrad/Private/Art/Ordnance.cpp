#include "Art/Works.h"

namespace Volga
{
namespace
{
void Sleeve(Mesh& g,Vec wrist)
{
    const Vec elbow={-.247,.19,-.344};
    const Vec d=Unit(wrist-elbow);
    g.Tube(elbow,wrist,.093,0x767047,9,.057);
    g.Tube(wrist-d*.113,wrist-d*.079,.071,0x686340,9,.074);
    g.Tube(wrist-d*.049,wrist,.067,0x5b583e,9,.061);
    g.Tube(wrist-d*.018,wrist-d*.012,.064,0x948959,9);
    g.Tube(wrist-d*.013,wrist+d*.048,.046,0xb77852,8,.043);
}
}

Mesh Clip()
{
    Mesh g;
    g.Block({-.024,0.,.024},{.009,.015,.074},.002,0x827357);
    for(int i=0;i<5;++i)
    {
        const Vec p={-.027,0.,i*.0126};
        g.Tube(p,p+North*.047,.006,0xc19451,7,.0057);
        g.Tube(p+North*.045,p+North*.061,.0057,0xb2793b,7,.0039);
        g.Tube(p+North*.061,p+North*.079,.0039,0x985538,7,.001);
    }
    Sleeve(g,{-.007,.091,.104});
    g.Ellipsoid({0.,.061,.095},{.046,.04,.064},0xc68660,8,5);
    g.Tube({-.031,.066,.091},{-.007,.004,.071},.018,0xc98760,7,.014);
    for(int i=0;i<4;++i)
    {
        const Vec tip={.047-i*.011,.018,.069+i*.016};
        g.Tube(tip+East*.057,tip,.016,0xb87752,7,.012);
        g.Tube(tip,tip+Vec{-.024,-.024,-.004},.012,0xd49268,6,.01);
    }
    return g;
}

Mesh Grenade(bool held)
{
    Mesh g;
    // A cast oval with a recessed grid. Individual lugs catch the light.
    constexpr Color green=0x565b39, neck=0x657059;
    g.Ellipsoid({0.,0.,-.002},{.029,.029,.043},0x303729,10,6);
    constexpr double z[]={-.045,-.035,-.02,-.003,.014,.03,.04};
    constexpr double radius[]={.013,.026,.032,.034,.033,.026,.016};
    for(int row=0;row<6;++row)
    {
        for(int col=0;col<10;++col)
        {
            Vec corners[4];
            for(int i=0;i<4;++i)
            {
                const int j=row+int(i>=2);
                const double theta=Pi*.2*(col+((i==1||i==2)?.949:.051));
                corners[i]=Direction(theta)*radius[j]+Up*(z[j]+(i<2?.00094:-.00094));
            }
            const Color c=Tint(green,.94+.08*std::cos(11.*row+4.*col));
            g.Quad(corners[0],corners[1],corners[2],corners[3],c);
            for(int i=0;i<4;++i)
            {
                const int j=(i+1)%4;
                g.Quad(corners[j],corners[i],corners[i]*.72,corners[j]*.72,Tint(c,.61));
            }
        }
    }
    g.Tube(Up*.038,Up*.046,.018,neck,8,.015);
    g.Tube(Up*.046,Up*.064,.0104,0x63695b,10);
    g.Tube(Up*.058,Up*.068,.0125,0x857e63,9);
    g.Block({.004,0.,.068},{.038,.014,.005},.002,0x92917a);
    if(held)
    {
        g.Beam({.02,0.,.068},{.039,0.,.03},.014,.004,0x88866c);
        g.Beam({.039,0.,.03},{.038,0.,-.019},.014,.004,0x707364);
        g.Tube({-.008,-.015,.061},{-.008,.014,.061},.002,0xbcb29b,7);
        g.Hoop({-.019,-.019,.05},{-.58,.84,.21},.016,.0015,0xbdbaa3,12);
    }
    return g;
}
Mesh ThrowingHand()
{
    Mesh g;
    constexpr Color skin=0xc88560;
    Sleeve(g,{-.064,.059,-.084});
    g.Ellipsoid({-.018,.044,-.026},{.059,.029,.054},skin,9,5);
    g.Tube({-.038,.052,.006},{-.044,.012,.023},.022,skin,7,.017);
    g.Tube({-.044,.012,.023},{-.028,-.015,.029},.017,0xd9966a,7,.014);
    g.Ellipsoid({-.028,-.015,.029},{.015,.014,.014},0xd9966a,7,4);
    for(int i=0;i<4;++i)
    {
        const double z=.018-i*.019;
        const Vec start={.026,.04,z},joint={.044-i*.002,-.002,z-.004};
        const Vec tip={.011,-.034+i*.003,z-.011};
        const auto c=Tint(skin,1.02-.047*i);
        g.Tube(start,joint,.014,c,7,.0115);
        g.Tube(joint,tip,.0115,c,7,.01);
        g.Ellipsoid(tip,{.012,.01,.011},c,7,4);
    }
    return g;
}
}
