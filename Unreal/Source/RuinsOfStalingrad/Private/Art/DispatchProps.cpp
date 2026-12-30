#include "Art/Loadout.h"

namespace Volga::Gear
{
Mesh Case()
{
    Mesh g;
    const Color oak=0x8c5532,border=0x5a3521;
    g.Block({0.,0.,.15},{.452,.161,.291},.036,oak);
    g.Block({0.,0.,.229},{.461,.176,.137},.022,0xad7041);
    g.Block({0.,0.,.296},{.446,.178,.039},.018,border);
    g.Block({0.,0.,.361},{.176,.034,.024},.011,oak);
    for(double s:{-1.,1.})
    {
        g.Beam({.105*s,0.,.298},{.082*s,0.,.36},.027,.019,border);
        g.Block({.104*s,0.,.317},{.047,.042,.014},.006,Brass);
        g.Block({.236*s,0.,.16},{.053,.123,.197},.012,border);
        g.Box({.145*s,0.,.16},{.038,.186,.311},border);
        for(double dir:{-1.,1.})
        {
            g.Box({.145*s,.096*dir,.132},{.052,.012,.053},0xd39b49);
            g.Box({.145*s,.104*dir,.132},{.031,.006,.032},border);
            g.Box({.145*s,.109*dir,.121},{.008,.006,.021},Gold);
            g.Tube({s*.195,dir*.086,.244},{s*.195,dir*.092,.244},.007,Gold,7);
        }
        g.Block({0.,.096*s,.204},{.169,.014,.111},.005,Paper);
        for(int j=0;j<3;++j)g.Box({.0,.105*s,.222-j*.022},{j==0?.121:.091,.004,.008},j?Iron:Burnt);
        g.Box({0.,s*.092,.046},{.267,.009,.034},0xe8af42);
    }
    return g;
}
Mesh Telephone(int team)
{
    Mesh g;
    const Color side=team?0x9c4938:0x45728a,army=team?0x626344:0x485653;
    g.Block({0.,0.,.202},{.711,.528,.387},.046,army);
    g.Block({0.,0.,.391},{.709,.547,.053},.018,0x2e3936);
    for(double s:{-1.,1.})
    {
        g.Box({.261*s,0.,.212},{.055,.531,.406},Tar);
        g.Box({0.,.265*s,.256},{.411,.022,.172},Tar);
        g.Box({0.,.273*s,.129},{.425,.013,.063},side);
        for(int j=0;j<7;++j)g.Box({.034*j-.162,.282*s,.256},{.012,.011,.098},Metal);
        g.Tube({.127,.263*s,.259},{.127,.304*s,.259},.061,Metal,10);
        g.Tube({.127,.302*s,.259},{.127,.319*s,.259},.043,Iron,9);
        g.Box({.127,.321*s,.276},{.007,.015,.034},Paper);
        g.Box({.255*s,.012,.427},{.056,.277,.029},Iron);
        g.Box({.265*s,.012,.525},{.03,.08,.22},Metal);
    }
    Vec center={.0,.029,.605};
    g.Tube(center-North*.214,center+North*.214,.149,0x3c3129,16);
    for(int j=0;j<26;++j)
    {
        Vec b=center+North*(-.206+.016*j);
        g.Tube(b,b+North*.013,.153,j%3==0?0x604737:0x514032,14);
    }
    for(double s:{-1.,1.})
    {
        Vec p=center+North*(s*.202);
        g.Tube(p,p+North*(s*.025),.202,side,14);
        g.Tube(p+North*(s*.025),p+North*(s*.044),.063,Tar,9);
        g.Tube(p+North*(s*.044),p+North*(s*.112),.021,Metal,7);
    }
    g.Beam({.303,.029,.605},{.314,-.096,.507},.032,.026,Iron);
    g.Tube({.314,-.096,.507},{.414,-.096,.507},.021,Wood,7);
    g.Tube({-.328,-.221,.368},{-.328,-.221,1.363},.0094,Iron,6,.004);
    g.Box({-.267,-.221,1.279},{.124,.009,.094},side);
    g.Box({-.271,-.221,1.277},{.028,.011,.066},Paper);
    g.Tube({.0,.162,.578},{.272,.319,.077},.009,Tar,6);
    g.Tube({.272,.319,.077},{.75,.408,.011},.009,Tar,6);
    return g;
}
Mesh Cloud(int variation)
{
    Mesh g;
    Random rng{uint32_t(847+variation*134)};
    g.Stone({0.,0.,0.},{.806,.832,.793},0x787e79,rng,10);
    for(int j=0;j<9;++j)
    {
        const auto p=Direction(j*2.396,rng.Range(-1.36,1.42))*rng.Range(.342,.676);
        const double r=rng.Range(.339,.581);
        const auto c=Mix(0x555e59,0xaab1aa,Clamp(.48+p.z*.568+rng.Range(-.06,.06)));
        g.Ellipsoid(p,{r,r*1.041,r*.96},c,7,4);
    }
    return g;
}
}
