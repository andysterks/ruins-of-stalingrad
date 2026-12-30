#include "Art/Loadout.h"

namespace Volga::Gear
{
using namespace Volga::Play;
namespace
{
constexpr Color Blue=0x424c54,Blued=0x2b353c,Cut=0x64717a,Nickel=0x889399;
constexpr Color Oak=0x955737,Oil=0x683c29,Bakelite=0x51312a,Trim=0x242629;
constexpr double Finger=.0108;
void Grip(Mesh& g,Vec top,double len,Color cover)
{
    const Vec b=top-Vec{.026,0.,len};
    g.Beam(top,b,.043,.054,Blued);
    for(double s:{-1.,1.})
    {
        auto offset=East*(s*.022);
        g.Beam(top+offset,b+offset,.009,.046,cover);
        for(int j=0;j<7;++j)
        {
            auto start=top+offset+Vec{.018-j*.006,s*.0033,-.011};
            g.Beam(start,start+Vec{-.019,0.,-len+.021},.003,.002,Tint(cover,1.43));
        }
        g.Tube(b+offset+Up*.017,b+offset+Up*.017+East*(s*.006),.0047,Nickel,6);
    }
    g.Block(b,{.062,.048,.014},.003,Iron);
    const auto a=top+North*.018;
    g.Beam(a-Up*.043,a+Vec{.046,0.,-.043},.015,.006,Blue);
    g.Beam(a+Vec{.046,0.,-.043},a+North*.051,.015,.006,Blue);
    g.Beam(a+North*.029,a+Vec{.018,0.,-.028},.009,.008,Blue);
}
void Sights(Mesh& g,int type)
{
    const auto& m=Models[type];
    const double x=m.front,h=m.axis,y=m.rear;
    const bool shortArms=type>=Walther;
    const double notch=shortArms?.0056:.0073;
    g.Block({x,0.,.005+h*.36},{shortArms?.017:.022,.016,h*.72-.002},.0019,Blued);
    g.Box({x,0.,h*.811},{.012,shortArms?.0028:.0034,h*.391},0x151b20);
    g.Box({x-.0065,0.,h-.0027},{.0013,.0029,.0022},0xd8c198);
    if(type==MP40 || type==Mosin || type==Shpagin || type==Kar98)
        g.Hoop({x,0.,h-.002},North,type==MP40?.023:.0185,.0022,Blued,12);
    if(!shortArms)
    {
        g.Block({y+.024,0.,h*.58},{.092,.028,h*.51},.006,Blue);
        g.Block({y+.035,0.,h-.009},{.113,.026,.008},.0031,Trim);
        for(int i=0;i<6;++i) for(double sign:{-1.,1.})
            g.Box({y+.016+i*.011,sign*.009,h-.0047},{.0018,i%2?.005:.008,.0009},Nickel);
        g.Block({y+.062,0.,h-.0063},{.015,.038,.006},.002,Cut);
    }
    g.Box({y,0.,h-.008},{.014,.036,.006},Blued);
    for(double s:{-1.,1.})
        g.Block({y,s*(notch+.005),h-.00086},{.013,.010,.010},.002,0x20242b);
}
void Cover(Mesh& g,double start,double end,double radius,int rows,int sides)
{
    g.Tube({start,0.,0.},{end,0.,0.},radius*.81,0x171c20,sides);
    for(int row=0;row<rows;++row)
    {
        const double x=start+(end-start)*row/rows;
        g.Tube({x,0.,0.},{x+.012,0.,0.},radius,Blue,sides);
    }
    for(int j=0;j<sides;++j)
    {
        const Vec a{0.,radius*std::cos(2.*Pi*j/sides),radius*std::sin(2.*Pi*j/sides)};
        g.Tube(a+North*start,a+North*end,radius*.142,Tint(Blue,.9+.13*(j%3)),5);
    }
}
void Stock(Mesh& g,double end,Color timber)
{
    g.Block({-.159,0.,-.079},{.191,.056,.118},.012,timber);
    g.Beam({-.112,0.,-.071},{end,0.,-.032},.059,.077,timber);
    g.Block({-.251,0.,-.079},{.017,.054,.114},.005,Blued);
    for(double s:{-1.,1.})g.Beam({-.21,s*.027,-.061},{.059,s*.028,-.054},.004,.006,Tint(timber,1.26));
}
void Ring(Mesh& g,double x,double r,double w,Color c)
{
    g.Tube({x,0.,0.},{x+w,0.,0.},r,c,10);
}
void Glove(Mesh& g,Vec top,int team,bool left=false)
{
    const Color skin=team?0xbb805e:0xb37a57;
    const Color cloth=team?0x776943:0x53625e;
    const double sign=left?-1.:1.;
    Vec wrist=top+Vec{-.062,sign*.035,-.098};
    Vec elbow=wrist+Vec{-.228,sign*.167,-.226};
    const Vec d=Unit(wrist-elbow);
    g.Tube(elbow,wrist,.081,cloth,8,.058);
    g.Tube(wrist-d*.112,wrist-d*.081,.073,Tint(cloth,1.18),8,.071);
    g.Tube(wrist-d*.056,wrist,.068,Tint(cloth,.78),8,.056);
    g.Tube(wrist-d*.018,wrist-d*.012,.061,Tint(cloth,1.4),8,.060);
    g.Tube(wrist,wrist+Vec{.029,-sign*.007,.032},.044,skin,8,.039);
    g.Ellipsoid(top+Vec{-.026,sign*.023,-.055},{.048,.038,.061},skin,9,5);
    const Vec thumb=top+Vec{.042,-sign*.029,-.043};
    g.Tube(wrist+Vec{.016,0.,.039},thumb,.022,Tint(skin,1.08),7,.015);
    const Vec tip=thumb+Vec{.026,-sign*.003,.019};
    g.Tube(thumb,tip,.016,Tint(skin,1.09),7,.012);
    for(int j=0;j<4;++j)
    {
        const Vec at=top+Vec{-.007,.032*sign,-.025-j*.017};
        const Vec b=at+Vec{.044-j*.002,sign*-.009,.0015};
        const Vec c=b+Vec{.001,-sign*(j?.045:.026),-.004};
        g.Tube(at,b,Finger*1.17,Tint(skin,.97-.04*j),7,Finger);
        g.Tube(b,c,Finger,Tint(skin,1.13-.037*j),7,Finger*.84);
    }
}
void SMG(Mesh& g,int type,bool player)
{
    if(type==MP40)
    {
        if(!player)
        {
            for(double s:{-1.,1.})
            {
                g.Tube({-.21,s*.018,-.05},{.131,s*.032,-.057},.0073,Blue,7);
                g.Tube({.13,s*.021,-.046},{.13,s*.038,-.046},.022,Iron,9);
            }
            g.Beam({-.22,0.,.004},{-.21,0.,-.129},.04,.016,Blue);
        }
        Grip(g,{.179,0.,-.063},.118,Bakelite);
        g.Block({.251,0.,-.04},{.273,.056,.062},.014,Bakelite);
        g.Block({.292,0.,-.03},{.202,.058,.039},.012,Blue);
        for(double sign:{-1.,1.})
            for(int i=0;i<3;++i)g.Beam({.225,.028*sign,-.047-i*.005},{.329,.028*sign,-.047-i*.005},.003,.003,Trim);
        Ring(g,.089,.026,.335,Blue);
        Ring(g,.077,.029,.024,Blued);
        Ring(g,.204,.028,.018,Cut);
        Ring(g,.288,.0268,.014,Blued);
        Ring(g,.414,.032,.034,Blued);
        Ring(g,.441,.013,.255,Blue);
        Ring(g,.656,.018,.025,Iron);
        Ring(g,.697,.015,.02,Trim);
        g.Block({.528,0.,-.016},{.184,.011,.009},.004,Blue);
        g.Block({.357,0.,-.054},{.07,.047,.078},.007,Blue);
        for(int i=0;i<5;++i) g.Box({.36,-.024,-.038-.008*i},{.04,.003,.003},Cut);
        g.Tube({.364,-.018,-.056},{.364,-.034,-.056},.009,Iron,8);
        g.Block({.241,-.022,.011},{.154,.012,.012},.003,Trim);
        g.Block({.349,.018,.016},{.079,.019,.011},.004,Trim);
    }
    else
    {
        Stock(g,.29,Oil);
        g.Block({.273,0.,-.034},{.309,.063,.065},.013,Oak);
        g.Block({.288,0.,.0},{.331,.062,.053},.021,Blue);
        g.Box({.306,0.,.026},{.18,.029,.002},Cut);
        for(double s:{-1.,1.})g.Box({.25,s*.032,-.011},{.181,.004,.013},Blued);
        g.Block({.316,0.,.018},{.084,.045,.022},.004,Blued);
        Cover(g,.439,.694,.03,7,8);
        Ring(g,.683,.032,.043,Blue);
        Ring(g,.725,.017,.006,Tar);
        for(double s:{-1.,1.}) g.Box({.416,s*.029,-.018},{.014,.012,.054},Metal);
        g.Block({.259,.029,.004},{.126,.008,.017},.003,Trim);
        g.Beam({.189,0.,-.057},{.21,0.,-.103},.014,.007,Iron);
        g.Beam({.211,0.,-.103},{.284,0.,-.096},.014,.007,Iron);
        g.Beam({.284,0.,-.096},{.289,0.,-.049},.014,.007,Iron);
    }
}
void MachineGun(Mesh& g,int type)
{
    const bool pan=type==Degtyaryov;
    if(pan)
    {
        Stock(g,.226,Oil);
        g.Block({.318,0.,-.006},{.375,.078,.079},.014,Blued);
        g.Block({.339,0.,.026},{.264,.094,.024},.006,Blue);
        Ring(g,.487,.025,.384,Iron);
        g.Tube({.42,0.,-.056},{.802,0.,-.046},.014,Blue,8);
        g.Beam({.2,0.,-.037},{.208,0.,-.095},.012,.008,Iron);
        g.Beam({.208,0.,-.095},{.291,0.,-.095},.014,.008,Iron);
        g.Beam({.291,0.,-.095},{.31,0.,-.037},.012,.008,Iron);
        g.Block({.291,.037,.0},{.149,.009,.026},.004,Trim);
        g.Tube({.996,0.,0.},{1.08,0.,0.},.014,Blued,9,.031);
    }
    else
    {
        g.Block({-.178,0.,-.044},{.151,.063,.143},.021,Oil);
        g.Tube({-.17,0.,-.019},{.158,0.,.0},.055,Oil,10,.033);
        Grip(g,{.179,0.,-.048},.12,0x332a25);
        Ring(g,.085,.036,.388,Blue);
        Ring(g,.074,.039,.053,Blued);
        g.Block({.314,0.,.0},{.232,.086,.07},.009,Blue);
        g.Block({.312,0.,.034},{.236,.073,.033},.012,Blued);
        g.Block({.292,0.,.051},{.109,.032,.003},.001,Blue);
        g.Tube({.217,-.046,.039},{.217,.046,.039},.011,Cut,8);
        g.Tube({.419,-.042,.035},{.419,.042,.035},.009,Cut,8);
        Ring(g,.44,.038,.029,Trim);
        g.Block({.269,.043,0.},{.222,.009,.012},.002,Trim);
        g.Tube({1.006,0.,0.},{1.101,0.,0.},.021,Blue,9,.033);
    }
    Cover(g,.476,.86,.03,9,9);
    Ring(g,.831,.033,.026,Blued);
    Ring(g,.858,.014,.19,Blue);
    Ring(g,.966,.02,.042,Blued);
    for(double s:{-1.,1.})
    {
        g.Tube({.568,s*.053,-.072},{.845,s*.019,-.022},.009,Blue,7);
        g.Box({.561,s*.048,-.071},{.021,.011,.04},Blued);
    }
}
void Pistol(Mesh& g,int type)
{
    const bool walther=type==Walther;
    Grip(g,{.158,0.,-.022},.114,walther?Bakelite:Trim);
    g.Block({.182,.0,-.018},{.202,.042,.028},.009,Blued);
    Ring(g,.17,.014,.147,Blue);
    Ring(g,.301,.015,.018,Blued);
    g.Block({.091,0.,.001},{.021,.016,.026},.004,Blued);
    g.Tube({.084,-.008,.019},{.084,.008,.019},.006,Cut,7);
    if(walther)
        g.Tube({.091,-.022,-.004},{.103,-.022,.014},.005,Trim,6);
    else
    {
        g.Tube({.146,-.028,-.076},{.146,-.021,-.076},.013,Cut,9);
        g.Tube({.146,-.029,-.076},{.146,-.028,-.076},.009,Trim,9);
    }
}
}
Mesh Body(int gun,bool player)
{
    Mesh g;
    if(gun==Mosin || gun==Kar98)
    {
        // Shorter carbine furniture, sling fittings and a hooded foresight.
        if(gun==Mosin && player)return Volga::Rifle(true);
        if(gun==Mosin)return Volga::Rifle(false);
        Stock(g,.297,0x73402c);
        g.Block({.282,0.,-.034},{.301,.062,.086},.012,Oil);
        g.Block({.61,0.,-.016},{.517,.056,.064},.014,0x79422d);
        g.Block({.54,0.,.009},{.255,.043,.025},.009,0x945537);
        g.Beam({.392,-.028,-.024},{.739,-.028,-.019},.0031,.004,Oak);
        Ring(g,.069,.023,.306,Blued); Ring(g,.181,.0236,.156,Cut);
        g.Tube({.098,0.,.021},{.199,0.,.021},.003,Nickel,6);
        for(double x:{.149,.322,.386}) Ring(g,x,.025,.015,Iron);
        for(double x:{.627,.797,.849})g.Block({x,0.,-.014},{.024,.06,.071},.012,Blue);
        Ring(g,.809,.015,.168,Blued);
        Ring(g,.929,.016,.028,Blue);
        g.Tube({.775,0.,-.031},{.96,0.,-.022},.004,Blue,6);
        g.Beam({.184,0.,-.06},{.194,0.,-.104},.012,.006,Iron);
        g.Beam({.194,0.,-.104},{.255,0.,-.101},.013,.009,Iron);
        g.Beam({.255,0.,-.101},{.259,0.,-.048},.013,.009,Iron);
        g.Block({.31,0.,-.074},{.109,.044,.018},.007,Blue);
        g.Beam({.609,-.029,-.04},{.178,-.038,-.112},.017,.009,0x603929);
    }
    else if(gun<2) SMG(g,gun,player);
    else if(gun<=Degtyaryov) MachineGun(g,gun);
    else Pistol(g,gun);
    Sights(g,gun);
    if(player)
    {
        if(gun>=Walther) Glove(g,{.156,0.,-.021},Team(gun));
        else if(gun==MP40 || gun==MG34)Glove(g,{.181,0.,-.049},Team(gun));
    }
    else
    {
        g.Append(Action(gun),{});
        g.Append(Magazine(gun,false),{});
    }
    return g;
}
Mesh SupportHand(int gun,int team)
{
    Mesh g;
    if(gun==Mosin)return g;
    if(gun>=Walther)
    {
        Glove(g,{.16,-.032,-.039},team,true);
        return g;
    }
    const double h=Models[gun].hold;
    const bool vertical=gun==MP40;
    const bool wide=gun==MG34||gun==Degtyaryov;
    const Color coat=team?0x767047:0x536460,skin=0xb97a52;
    const Vec joint={h-.051,-.042,vertical?-.155:wide?-.13:-.097};
    const Vec elbow={.168,-.284,-.402};
    const Vec d=Unit(joint-elbow);
    g.Tube(elbow,joint,.083,coat,8,.056);
    g.Tube(joint-d*.155,joint-d*.115,.074,Tint(coat,1.14),8,.07);
    g.Tube(joint-d*.054,joint,.066,Tint(coat,.79),8,.057);
    g.Tube(joint-d*.025,joint-d*.019,.065,Tint(coat,1.39),8,.062);
    if(vertical)
    {
        g.Tube(joint,{h-.056,-.024,-.089},.041,skin,7,.037);
        g.Ellipsoid({h-.047,-.023,-.107},{.038,.036,.058},skin,8,5);
        g.Beam({h-.061,-.028,-.108},{h-.001,-.038,-.036},.03,.028,Tint(skin,1.12));
        for(int j=0;j<4;++j)
        {
            Vec p{h-.045,-.043,-.071-.018*j};
            g.Tube(p,p+North*.065,.0126,skin,6,.011);
            g.Tube(p+North*.065,p+Vec{.064,.062,.0},.012,skin,6,.009);
        }
        return g;
    }
    const Vec under={h,-.008,joint.z+.034};
    g.Tube(joint,under,.046,skin,8,.034);
    g.Ellipsoid(under,{.069,.047,.037},skin,8,5);
    g.Tube(joint+Up*.03,under+Vec{.024,-.041,.052},.02,skin,7,.016);
    g.Tube(under+Vec{.024,-.041,.052},under+Vec{.058,-.036,.066},.016,Tint(skin,1.18),7,.012);
    for(int j=0;j<4;++j)
    {
        const Vec a=under+Vec{.0195*j-.036,-.004,-.019};
        const Vec b=a+Vec{.0,.052,.029};
        g.Tube(a,b,.012,Tint(skin,1.02-j*.026),6,.011);
        g.Tube(b,b+Vec{.006,-.003,.049-.004*j},.012,skin,6,.009);
    }
    return g;
}
}
