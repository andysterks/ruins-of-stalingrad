#include "Art/Works.h"

namespace Volga
{
namespace
{
void Sleeve(Mesh& g,Vec wrist,int team=1)
{
    const Vec elbow={-.247,.19,-.344};
    const Vec d=Unit(wrist-elbow);
    const Color cloth=team?0x767047:0x536460;
    g.Tube(elbow,wrist,.093,cloth,9,.057);
    g.Tube(wrist-d*.113,wrist-d*.079,.071,team?0x686340:0x425551,9,.074);
    g.Tube(wrist-d*.049,wrist,.067,team?0x5b583e:0x414f4b,9,.061);
    g.Tube(wrist-d*.018,wrist-d*.012,.064,team?0x948959:0x718378,9);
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
Mesh StickGrenade(bool held)
{
    Mesh g;
    // Grip origin in the hand, balance nearer the head for the tumbling mesh.
    const Vec grip=Up*(held?0.:-.112);
    auto ring=[&](double a,double b,double r,double top,Color c) {
        g.Tube(grip+Up*a,grip+Up*b,r,c,12,top);
    };
    constexpr Color field=0x505849,dark=0x30362f,lip=0x707360;
    ring(-.113,-.046,.0208,.0194,0xa97947);
    ring(-.046,.106,.0194,.0185,0xb08353);
    ring(.106,.143,.0185,.022,0x916643);
    ring(-.134,-.109,.022,.022,dark);
    ring(-.133,-.13,.0229,.0229,lip);
    ring(-.115,-.106,.0227,.022,field);
    ring(.123,.157,.023,.025,field);
    ring(.142,.146,.025,.025,lip);
    ring(.149,.16,.032,.035,dark);
    ring(.156,.254,.036,.036,field);
    ring(.153,.159,.0374,.0374,lip);
    ring(.246,.252,.0374,.0374,dark);
    ring(.253,.256,.029,.026,0x606755);
    // Muted paper remnants and a scratched seam. No labels or insignia.
    g.Block(grip+Vec{-.0356,0.,.208},{.002,.026,.039},.0009,0xb4ac85);
    for(int k=0;k<6;++k)
        g.Box(grip+Vec{-.0369,0.,.222-.005*k},{.0013,k%3==1?.011:.021,.002},0x454333);
    return g;
}
Mesh ThrowingHand(int team,bool released)
{
    Mesh g;
    constexpr Color skin=0xc88560;
    Sleeve(g,{-.064,.059,-.084},team);
    g.Ellipsoid({-.018,.044,-.026},{.059,.029,.054},skin,9,5);
    if(released)
    {
        g.Tube({-.038,.052,.006},{-.028,.004,.042},.021,skin,7,.015);
        g.Tube({-.028,.004,.042},{-.014,-.014,.055},.015,0xd9966a,7,.012);
        for(int i=0;i<4;++i)
        {
            const double z=.015-.019*i;
            const auto c=Tint(skin,1.02-.047*i);
            const Vec a={.018,.044,z},b={.073-.004*i,.032,z+.009-.006*i},tip=b+Vec{.039-i*.002,-.019,.004-i*.002};
            g.Tube(a,b,.013,c,7,.0115);
            g.Tube(b,tip,.0115,c,7,.009);
            g.Ellipsoid(tip,{.01,.009,.011},c,6,4);
        }
        return g;
    }
    g.Tube({-.038,.052,.006},{-.044,.012,.023},.022,skin,7,.017);
    g.Tube({-.044,.012,.023},{-.028,-.015,.029},.017,0xd9966a,7,.014);
    g.Ellipsoid({-.028,-.015,.029},{.015,.014,.014},0xd9966a,7,4);
    for(int i=0;i<4;++i)
    {
        const double z=.018-i*.019;
        const Vec start={.026,.04,z},joint={team?.044-i*.002:.031-i*.002,-.002,z-.004};
        const Vec tip={team?.011:.003,(team?-.034:-.026)+i*.003,z-.011};
        const auto c=Tint(skin,1.02-.047*i);
        g.Tube(start,joint,.014,c,7,.0115);
        g.Tube(joint,tip,.0115,c,7,.01);
        g.Ellipsoid(tip,{.012,.01,.011},c,7,4);
    }
    return g;
}
}
