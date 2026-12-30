#include "Art/Fracture.h"

namespace Volga::Breakage
{
namespace
{
constexpr Color Olive=0x4c5544,Dark=0x293930,Cold=0x778685,Glass=0x526873,Yellow=0xbb8b3d;
void CrossMark(Mesh& g,Vec p,double size,bool wing)
{
    for(int i=0;i<2;++i)
    {
        const double w=(i?.17:.284)*size;
        const auto c=i?0x151e1c:0xc8c8b0;
        auto bar=[&](double x,double y){
            g.Box(p,wing?Vec{x,y,.023+i*.013}:Vec{x,.023+i*.013,y},c);
        };
        bar(size,w);bar(w,size);
    }
}
void Wing(Mesh& g,double s)
{
    struct Rib {double y,z,x,a,h;};
    constexpr Rib rows[]={{.24,-.24,.61,1.87,.288},{1.81,-.87,.52,1.71,.21},{2.24,-.81,.48,1.63,.189},
        {4.21,-.62,.39,1.39,.149},{6.36,-.401,.257,1.048,.098},{6.72,-.377,.19,.87,.08},{6.91,-.359,.19,.54,.04}};
    Vec previous[6]{};
    for(int i=0;i<7;++i)
    {
        auto [y,z,x,a,h]=rows[i];
        const Vec p{x,s*y,z};
        Vec pts[]={p+North*a,p+North*(.56*a)+Up*h,p-North*(a*.32)+Up*(h*.89),p-North*a,
                   p-North*(.39*a)-Up*(h*.58),p+North*(a*.55)-Up*(h*.77)};
        for(int j=0;j<6 && i;++j)
        {
            const int k=(j+1)%6;
            const Color c=j<3?((j+i*2)%4<2?Dark:Olive):Cold;
            if(s>0.)g.Quad(previous[j],pts[j],pts[k],previous[k],c);
            else g.Quad(previous[k],pts[k],pts[j],previous[j],c);
        }
        std::copy(pts,pts+6,previous);
    }
    g.Beam({-1.23,2.04*s,-.94},{-.91,6.34*s,-.53},.29,.12,Dark);
    for(double y:{2.37,3.91,5.71})g.Beam({-.67,y*s,-1.07+.091*y},{-1.21,y*s,-1.14+.091*y},.089,.089,Iron);
    g.Beam({.62,1.78*s,-.67},{.59,1.91*s,-1.94},.32,.339,Dark);
    g.Ellipsoid({.77,s*1.91,-1.89},{.775,.211,.412},Olive,12,6);
    g.Tube({.79,s*1.91-.154,-2.01},{.79,s*1.91+.154,-2.01},.394,0x191919,12);
    for(double side:{-1.,1.})
        g.Tube({.79,s*1.91+.155*side,-2.01},{.79,s*1.91+.183*side,-2.01},.21,Iron,10);
    g.Beam({-.57,s*2.73,-.81},{-.51,s*5.06,-.61},.147,.093,Cold);
    g.Tube({1.67,s*2.65,-.73},{2.53,s*2.65,-.73},.074,Tar,8);
    g.Beam({-4.17,.11*s,.356},{-4.59,2.39*s,.39},1.321,.116,Olive);
    g.Beam({-4.26,.16*s,-.36},{-4.45,1.96*s,.37},.082,.074,Cold);
    // Markings lie tangent to the swept outer panels.
    for(double face:{-1.,1.})
    {
        Mesh cross;
        CrossMark(cross,{},1.01,true);
        for(auto& v:cross.vertices)v.z+=v.y*float(.092*s);
        g.Append(cross,{.47,4.74*s,-.562+(face>0.?.147:-.107)});
    }
}
}
Mesh DiveBomber()
{
    Mesh g;
    const Vec a{-5.41,0.,.158},b{-.75,0.,0.},c{2.81,0.,.064};
    g.Tube(a,b,.183,Olive,12,.771);
    g.Tube(b,c,.773,Dark,12,.621);
    g.Tube(c,{3.57,0.,.04},.623,Olive,12,.496);
    g.Tube({3.57,0.,.04},{3.82,0.,.04},.499,Yellow,12,.423);
    g.Tube({3.823,0.,.04},{4.35,0.,.04},.424,Dark,12,.068);
    g.Block({2.78,0.,-.491},{1.36,.877,.633},.125,Dark);
    g.Box({3.464,0.,-.511},{.04,.662,.432},Tar);
    for(int j=0;j<7;++j)g.Box({3.493,j*.097-.291,-.511},{.03,.027,.417},Metal);
    g.Block({-.134,0.,.68},{3.12,.963,.822},.221,Glass);
    g.Beam({-1.756,0.,.891},{1.35,0.,1.12},.772,.097,Dark);
    g.Box({-.09,0.,1.106},{1.67,.813,.077},Olive);
    for(double s:{-1.,1.})
    {
        Wing(g,s);
        for(double x:{-1.43,-.69,-.55,.26,1.04,1.31})
            g.Beam({x,s*.515,.56},{x*.85,s*.396,1.12},.064,.073,Dark);
        g.Box({-.12,s*.488,.722},{2.97,.051,.054},Olive);
        g.Beam({-1.74,s*.32,.717},{-2.66,s*.35,1.06},.077,.075,Iron);
        for(int i=0;i<6;++i)g.Beam({2.97-.207*i,.662*s,.116},{2.81-.207*i,.745*s,.103},.135,.13,Tar);
        CrossMark(g,{-2.56,.537*s,.062},.71,false);
    }
    g.Tube({-3.74,0.,.118},{-3.48,0.,.104},.383,Yellow,12,.419);
    g.Beam({-4.22,0.,.31},{-4.844,0.,1.78},.149,1.21,Olive);
    g.Beam({-5.223,0.,.026},{-5.441,0.,1.62},.124,.541,Dark);
    g.Beam({-.47,0.,1.02},{-.65,0.,2.1},.069,.077,Tar);
    g.Tube({-.65,0.,2.09},{-4.94,0.,1.83},.012,Tar,4);
    g.Beam({-4.391,0.,-.07},{-4.483,0.,-.59},.076,.103,Iron);
    g.Tube({-4.483,-.077,-.59},{-4.483,.077,-.59},.188,Tar,10);
    return g;
}
// Slender fuselage, paired vertical fins and outboard engine nacelles.
Mesh TwinEngine(bool soviet)
{
    Mesh g;
    constexpr Color red=0xab3026;
    const auto stripe=soviet?red:Yellow;
    const auto badge=[&](Mesh& dest,Vec center,double size,bool wing){
        if(!soviet){CrossMark(dest,center,size,wing);return;}
        const auto corner=[&](int index){
            const double a=index*(Pi/5.);
            const double radius=size*(index%2?.209:.555);
            const double x=radius*std::cos(a),y=radius*std::sin(a);
            return center+(wing?Vec{x,y,0.}:Vec{y,0.,x});
        };
        for(int k=0;k<10;++k)
        {
            const auto a=corner(k),b=corner(k+1);
            dest.Tri(center,a,b,red);
            dest.Tri(center,b,a,red);
        }
    };
    for(int i=0;i<Drops;++i)
    {
        const double x=RackPosition(i);
        g.Box({x,0.,-.669},{.21,.216,.494},Dark);
        g.Box({x,0.,-.875},{.76,.26,.087},Iron);
    }
    g.Tube({-7.72,0.,.316},{1.07,0.,0.},.245,Dark,12,.89);
    g.Tube({1.077,0.,0.},{5.92,0.,-.123},.89,Olive,12,.721);
    g.Tube({5.889,0.,-.118},{7.52,0.,-.145},.737,Glass,10,.235);
    g.Block({4.54,0.,.649},{3.18,1.47,.826},.239,Glass);
    g.Box({4.272,0.,1.046},{2.04,1.17,.097},Dark);
    g.Tube({6.147,0.,-.155},{6.221,0.,-.153},.687,Dark,10);
    g.Tube({6.846,0.,-.124},{6.94,0.,-.125},.471,Dark,10);
    g.Beam({3.33,0.,1.02},{2.82,0.,1.988},.081,.098,Iron);
    g.Tube({2.82,0.,1.988},{-6.902,0.,.62},.014,Tar,4);
    g.Tube({-4.428,0.,.195},{-4.02,0.,.179},.505,stripe,12,.533);
    for(double s:{-1.,1.})
    {
        g.Beam({.789,.18*s,.397},{.412,5.14*s,.54},3.98,.439,Dark);
        g.Beam({.522,s*5.124,.531},{-.087,s*9.138,.828},2.715,.282,Olive);
        g.Beam({-.29,s*9.107,.827},{-.616,s*9.916,.91},1.638,.169,Dark);
        g.Beam({-.664,s*9.871,.937},{-.741,s*10.121,.957},1.176,.125,Dark);
        g.Beam({-1.069,s*4.12,.481},{-1.329,s*9.35,.811},.418,.212,Iron);
        const Vec a{.02,3.417*s,.081};
        g.Tube(a-North*2.16,a+North*1.247,.24,Olive,10,.724);
        g.Tube(a+North*1.246,a+North*2.572,.723,Dark,12,.647);
        g.Tube(a+North*2.57,a+North*2.887,.647,stripe,12,.63);
        g.Tube(a+North*2.91,a+North*3.12,.592,Tar,12,.37);
        g.Tube(a+North*3.141,a+North*3.515,.314,Dark,10,.051);
        g.Beam({-6.78,.0,.52},{-7.094,s*3.478,.61},1.91,.149,Olive);
        g.Beam({-6.566,s*3.106,-.26},{-7.347,s*3.206,1.973},.219,1.567,Dark);
        g.Beam({-7.562,s*3.106,-.21},{-8.044,s*3.206,1.615},.161,.56,Olive);
        g.Tube({4.1,.57*s,1.11},{5.79,.571*s,.814},.041,Iron,6);
        for(double x:{3.561,4.412,5.177,5.692})
            g.Beam({x,.735*s,.481},{x-.133,.668*s,1.071},.071,.082,Dark);
        g.Tube({5.68,.571*s,.639},{7.47,.137*s,.021},.044,Dark,6);
        badge(g,{-2.679,.672*s,.12},.864,false);
        for(double up:{-1.,1.})
        {
            Mesh mark;
            badge(mark,{},1.32,true);
            for(auto& v:mark.vertices)v.z+=v.y*float(s*.074);
            g.Append(mark,{.111,s*7.33,.693+up*.15});
        }
    }
    return g;
}

Mesh Propeller()
{
    Mesh g;
    for(int i=0;i<3;++i)
    {
        const auto normal=Vec{0.,std::cos(2.*Pi*i/3.),std::sin(2.*Pi*i/3.)};
        g.Beam(normal*.13,normal*1.562,.136,.109,0x1a1e1a);
        g.Beam(normal*1.562,normal*1.71,.134,.104,Yellow);
    }
    return g;
}
Mesh BombCasing()
{
    Mesh g;
    g.Tube({-.56,0.,0.},{.63,0.,0.},.218,0x38413a,10);
    g.Tube({.633,0.,0.},{.92,0.,0.},.219,0x444a3b,10,.091);
    g.Tube({-.56,0.,0.},{-1.051,0.,0.},.217,Dark,10,.082);
    g.Tube({.427,0.,0.},{.493,0.,0.},.223,Yellow,10);
    g.Box({-.96,0.,0.},{.672,.047,.553},Iron);
    g.Box({-.96,0.,0.},{.672,.553,.047},Iron);
    return g;
}
Mesh ChargeBag()
{
    Mesh g;
    g.Block({.071,0.,0.},{.157,.474,.316},.035,0x766742);
    g.Box({.142,0.,.067},{.035,.473,.167},0x574e3b);
    for(double s:{-1.,1.})
    {
        g.Box({.077,s*.141,.0},{.179,.045,.323},0x473c2b);
        g.Box({.169,s*.143,-.014},{.015,.063,.051},Brass);
    }
    g.Beam({.073,-.157,.156},{.073,.127,.234},.046,.032,Wood);
    return g;
}

// First-person props, in metres, with the wrist at the origin. X points
// out of the bag towards the player, positive Y is the wearer's left.
Mesh PlantingHand(bool left)
{
    Mesh g;
    constexpr Color skin=0xb37a57;
    const double side=left?1.:-1.;
    const auto at=[&](double x,double y,double z){return Vec{x,y*side,z};};
    const Vec palm=at(-.015,-.016,.058);
    g.Tube({0.,0.,-.023},palm,.039,skin,8,.033);
    g.Ellipsoid(palm,{.028,.046,.055},skin,8,5);
    for(int j=0;j<4;++j)
    {
        const double y=-.048+.021*j;
        const double height=.133+(j==1?.007:j==3?-.018:0.);
        const Vec root=at(-.011,y,.079-.003*j);
        const Vec joint=at(-.027,y-.012,height);
        const Vec tip=at(-.045,y-.012,height+.024);
        const Color c=Tint(skin,1.06-.046*j);
        g.Ellipsoid(root,{.015,.014,.016},c,6,4);
        g.Tube(root,joint,.0135,c,7,.011);
        g.Tube(joint,tip,.011,Tint(c,1.08),7,.009);
        g.Ellipsoid(tip,{.01,.01,.01},c,6,4);
    }
    const Vec joint=at(-.009,-.068,.042),tip=at(-.036,-.084,.081);
    g.Tube(at(-.006,-.021,.022),joint,.023,skin,7,.018);
    g.Tube(joint,tip,.018,Tint(skin,1.08),7,.014);
    g.Ellipsoid(tip,{.014,.014,.015},Tint(skin,1.06),6,4);
    return g;
}

Mesh PlantingSleeve()
{
    Mesh g;
    constexpr Color cloth=0x53625e;
    g.Tube({},North,.081,cloth,9,.055);
    g.Tube(North*.443,North*.50,.075,Tint(cloth,1.07),9,.081);
    g.Tube(North*.5,North*.572,.081,Tint(cloth,.84),9,.067);
    g.Tube(North*.572,North*.641,.068,Tint(cloth,.95),9,.074);
    g.Tube(North*.641,North*.69,.074,Tint(cloth,.94),9,.067);
    g.Tube(North*.69,North*.78,.068,Tint(cloth,.84),9,.065);
    g.Tube(North*.78,North*.922,.065,Tint(cloth,1.09),9,.062);
    g.Tube(North*.922,North*.985,.063,Tint(cloth,.68),9,.057);
    g.Tube(North*.948,North*.958,.062,Tint(cloth,1.28),9,.061);
    return g;
}
}
