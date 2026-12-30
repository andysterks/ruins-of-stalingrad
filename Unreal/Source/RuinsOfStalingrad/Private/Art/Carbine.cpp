#include "Art/Works.h"

namespace Volga
{
Mesh Bolt()
{
    Mesh g;
    g.Tube({-.034,0.,0.},{.092,0.,0.},.019,0x545e65,9);
    g.Tube({-.051,0.,0.},{-.031,0.,0.},.023,0x38434d,9);
    g.Tube({.0,.012,0},{.018,.066,-.008},.009,0x596775,8);
    g.Ellipsoid({.018,.067,-.009},{.017,.016,.016},0x525b67,9,5);
    return g;
}

Mesh Rifle(bool firstPerson)
{
    Mesh g;
    const Color walnut=0x76432e, light=0x945d39, steel=0x41494e, leather=0x573f31;
    // Vertices are relative to the bore. Ring sights meet the camera centre
    // at 35 mm above the axis when the player shoulders the rifle.
    g.Beam({-.14,0,-.075},{.248,0,-.024},.058,.083,walnut);
    g.Block({.296,0,-.023},{.344,.06,.062},.014,walnut);
    g.Block({.609,0,-.018},{.459,.054,.051},.014,walnut);
    g.Block({.601,0,.002},{.425,.044,.023},.009,light);
    g.Beam({.36,-.027,-.025},{.724,-.023,-.022},.003,.004,leather);
    g.Block({.308,0,-.066},{.111,.039,.053},.009,steel);
    g.Tube({.122,0,.0},{.421,0,0},.022,steel,10);
    g.Tube({.201,.0,.0},{.353,0,0},.0227,0x5d6974,9);
    for(double x:{.131,.192,.361})
        g.Tube({x,0,0},{x+.021,0,0},.0237,0x272f39,10);
    if(!firstPerson) g.Append(Bolt(),{.166,0.,0.});
    for (double x:{.547,.767,.822})
        g.Block({x,0,-.015},{.022,.058,.061},.012,Iron);
    g.Tube({.787,0,0},{1.062,0,0},.013,0x2d343a,9,.011);
    g.Tube({.809,0,-.023},{1.039,0,-.023},.0045,Metal,6);
    g.Tube({1.023,0,0},{1.057,0,0},.016,0x202935,8);
    g.Block({.437,0,.016},{.117,.031,.014},.003,Iron);
    for(int k=0;k<8;++k) g.Box({.399+k*.011,0.,.023},{.002,.019,.0014},Metal);
    g.Block({.407,0,.026},{.014,.034,.006},.0015,Tar);
    for(double s:{-1.,1.}) g.Box({.407,s*.0108,.032},{.015,.0124,.009},Tar);
    g.Box({1.037,0,.022},{.014,.008,.021},Iron);
    g.Box({1.037,0,.032},{.009,.004,.009},Tar);
    g.Hoop({1.037,0,.032},North,.0185,.0022,Iron,11);
    g.Beam({.717,.029,-.038},{.296,.041,-.117},.018,.01,leather);
    if(!firstPerson)
    {
        g.Block({-.158,0.,-.079},{.193,.059,.109},.018,walnut);
        g.Block({-.254,0.,-.079},{.014,.056,.107},.006,steel);
        g.Beam({-.23,-.03,-.055},{-.066,-.03,-.062},.004,.009,light);
        g.Beam({.103,0,-.065},{.11,0,-.116},.012,.009,steel);
        g.Beam({.11,0,-.116},{.197,0,-.113},.012,.009,steel);
        g.Beam({.197,0,-.113},{.211,0,-.067},.013,.009,steel);
        g.Beam({.151,0,-.078},{.158,0,-.101},.009,.009,steel);
        return g;
    }

    // A tapered sleeve, cuff, palm and individually bent finger silhouettes.
    const Color coat=0x767047, cuff=0x625f43, skin=0xc28359;
    const Vec wrist={.459,-.035,-.108};
    g.Tube({.162,-.283,-.394},wrist,.079,coat,8,.053);
    g.Tube({.311,-.156,-.259},{.356,-.121,-.208},.069,0x6c6748,8,.066);
    g.Tube(wrist-Vec{.033,.028,.025},wrist+Vec{.012,.007,.012},.063,cuff,8,.057);
    g.Tube(wrist+Vec{.002,0,.002},wrist+Vec{.011,.007,.011},.0578,0x938657,8,.057);
    g.Ellipsoid(wrist+Vec{.038,.024,.037},{.073,.047,.037},skin,8,5);
    g.Tube(wrist,wrist+Vec{.048,.026,.036},.039,skin,7,.035);
    g.Tube({.485,-.044,-.073},{.529,-.037,-.013},.0215,skin,7,.015);
    g.Tube({.529,-.037,-.013},{.562,-.032,-.004},.016,0xd59468,7,.012);
    for (int j=0;j<4;j++)
    {
        const double x=.487+j*.0195;
        const Vec a={x,.035,-.062};
        g.Tube({x,-.011,-.084},a,.013,skin,6,.011);
        g.Tube(a,a+Vec{.006,-.002,.043-j*.002},.0115,Tint(skin,1.04-j*.022),6,.009);
    }
    return g;
}
}
