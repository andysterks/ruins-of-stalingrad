#include "Art/Works.h"

namespace Volga
{
void Works::Luggage(Vec p,double yaw,int count)
{
    for(int row=0;row<count;++row)
    {
        const Vec a=p+Up*(row*.26);
        const auto paint=Mix(0x503b2e,0x865736,rng.Unit());
        const double r=yaw+.12*std::sin(row*1.644);
        const auto dir=Direction(r),side=dir.Right();
        main.Block(a+Up*.13,{.76,.446,.258},.04,paint,r);
        for(double s:{-1.,1.})
        {
            main.Box(a+Up*.13+dir*(.238*s),{.051,.458,.268},Tint(paint,.69),r);
            main.Box(a+Up*.151+dir*(.179*s)+side*.224,{.045,.019,.048},Brass,r);
        }
        main.Box(a+Up*.122+side*.237,{.18,.044,.046},Iron,r);
    }
    solid.Box(p+Up*(.13*count),{.77,.462,.26*count},0,yaw);
}

void Works::Canopy(Vec foot,Vec along,double size,Color cloth)
{
    Vec normal=along.Right();
    for(double side:{-.5,.5})
    {
        const Vec p=foot+along*(size*side);
        main.Box(p+Up*1.33,{.109,.109,2.66},Wood);
        solid.Box(p+Up*1.29,{.14,.14,2.58},0);
        main.Beam(p+Up*2.67,p+Up*2.41+normal*1.63,.092,.076,Wood);
        main.Beam(p+Up*1.58,p+Up*2.48+normal*1.199,.076,.072,Wood);
    }
    for(int i=0;i<9;++i)
    {
        const Vec p=foot+along*(size*(i/9.-.5))+Up*2.73,q=p+along*(size/9.);
        const Vec down=normal*1.68-Up*.28,v=down-Up*(.221+.044*(i%2));
        const auto col=i%2?Tint(cloth,.81):cloth;
        main.Quad(p,q,q+down,p+down,col);
        main.Quad(p+down,q+down,q,p,Tint(col,.91));
        main.Quad(p+down,q+down,q+v,p+v,col);
        main.Quad(p+v,q+v,q+down,p+down,col);
    }
}
void Works::Carriage(Vec center,double yaw,bool tram)
{
    const Vec d=Direction(yaw),r=d.Right();
    const double half=tram?5.21:7.7,w=tram?1.227:1.468;
    const auto pt=[&](double x,double y,double z){return center+d*x+r*y+Up*z;};
    auto box=[&](double x,double y,double z,double l,double b,double h,Color c) {
        main.Box(pt(x,y,z),{l,b,h},c,yaw);
    };
    const Color paint=tram?0x9d4232:0x3e5d56;
    Mass(pt(0,0,.669),{2.*half,2.*w,.44},0x463e36,yaw);
    solid.Box(pt(0,0,.257),{2.*half-.74,2.*w-.41,.49},0,yaw);
    for(int j=-2;j<=2;++j) box(j*1.02,0,.35,.85,1.89,.45,Iron);
    for(double s:{-1.,1.})
    {
        for(double a:{-1.,1.}) for(double b:{-.74,.74})
        {
            const double x=a*(half-2.15)+b;
            const Vec p=pt(x,s*.81,.463);
            main.Tube(p-r*.114,p+r*.114,.389,Iron,12);
            main.Tube(p+r*.115*s,p+r*.162*s,.217,Tar,10);
            main.Tube(p+r*.162*s,p+r*.194*s,.104,Metal,8);
        }
        const Vec end=pt(s*half,0.,0.);
        Mass(end+Up*1.478,{.152,2.*w,1.173},paint,yaw);
        main.Box(end+Up*2.976,{.149,2.*w,.335},tram?Paper:paint,yaw);
        for(double y:{-w+.06,0.,w-.06})
            Mass(end+r*y+Up*2.435,{.135,.126,.87},tram?Lintel:Iron,yaw);
        const Vec lens=end+d*s*.092+Up*1.562;
        main.Tube(lens,lens+d*s*.192,.211,Iron,10,.174);
        main.Tube(lens+d*s*.194,lens+d*s*.211,.147,tram?Dust:Metal,10);
        main.Box(end+Up*.538+d*s*.16,{.315,1.34,.176},Tar,yaw);
        box(0,s*w,.767,2.*half,.12,.248,Iron);
        const double inner=half-1.41;
        Mass(pt(0,s*w,1.385),{2.*inner,.143,.99},paint,yaw);
        box(0,s*(w+.014),1.876,2.*inner,.191,.123,tram?Paper:Brass);
        box(0,s*w,3.028,2.*half,.174,.285,tram?Paper:paint);
        const int windows=tram?6:9;
        for(int j=0;j<=windows;++j)
        {
            const double x=inner*(2.*j/windows-1.);
            Mass(pt(x,s*w,2.402),{.115,.126,.998},tram?Lintel:Iron,yaw);
            if(j==windows) break;
            const double span=2.*inner/windows;
            if(j%3!=2)
            {
                const Vec a=pt(x+.062,s*w,1.942),b=pt(x+span-.059,s*w,1.942),c=a+Up*(j%2?.319:.681);
                main.Tri(a,b,c,0x455658);
                main.Tri(c,b,a,0x44575b);
            }
            box(x+span*.5,s*(w-.352),1.144,span-.04,.46,.128,0x78583f);
            box(x+.089,s*(w-.365),1.414,.123,.48,.834,0x654733);
        }
        // The middle aisle connects both open vestibules. Access from
        // either side by stairs with a rise low enough to walk up.
        for(double a:{-1.,1.}) for(int i=0;i<4;++i)
            Mass(pt(a*(half-.746),s*(w+.84-i*.221),.10+.206*i),{1.324,.235,.202},Iron,yaw);
        main.Lettering(pt(0.,s*(w+.084),1.206),r*s,tram?"17":"306",.37,Paper);
    }
    Mass(pt(0,0,3.244),{2.*half+.21,2.*w+.26,.208},0x394045,yaw);
    main.Block(pt(0,0,3.451),{2.*half-.63,2.*w-.27,.258},.125,0x545551,yaw);
    box(0,0,3.639,1.017,.781,.164,Tar);
    if(tram)
    {
        for(double s:{-1.,1.})
        {
            main.Beam(pt(.12,s*.317,3.681),pt(1.93,s*.41,4.74),.075,.076,Iron);
            main.Beam(pt(1.93,s*.41,4.74),pt(-.44,s*.516,5.646),.075,.076,Iron);
        }
        main.Beam(pt(-.44,-.86,5.646),pt(-.44,.86,5.646),.137,.079,Iron);
    }
    else for(int i=-3;i<=3;++i) main.Tube(pt(i*1.88,0.,3.57),pt(i*1.88,0.,3.829),.225,Iron,8,.164);
}
}
