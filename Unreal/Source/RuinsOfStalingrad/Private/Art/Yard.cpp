#include "Art/Works.h"

namespace Volga
{
void Works::Crate(Vec p,double l,double w,double h,double yaw)
{
    Mesh g;
    const Color c=Mix(0x735340,0xaa8761,rng.Range(.18,.92));
    const double t=std::min(.109,std::min(l,w)*.105);
    g.Box({0,0,h*.5},{l-t,w-t,h-.042},Tint(c,.8));
    for(double s:{-1.,1.})
    {
        for(double q:{-1.,1.})
        {
            g.Box({s*(l-t)*.5,q*(w-t)*.5,h*.5},{t,t,h},c);
            g.Box({s*(l-t)*.5,0.,h*.5+q*(h-t)*.5},{t,w-2.*t,t},Tint(c,1.04));
            g.Box({0.,s*(w-t)*.5,h*.5+q*(h-t)*.5},{l-2.*t,t,t},c);
        }
        const double y=s*(w*.5-t*.3),x=s*(l*.5-t*.3);
        g.Beam({x,-.5*w+t,t},{x,.5*w-t,h-t},t*.58,t,c);
        g.Beam({-.5*l+t,y,t},{.5*l-t,y,h-t},t*.58,t,c);
        g.Box({l*.295*s,0,h-.014},{.043,w-.023,.042},Iron);
    }
    g.Box({0,0,h-.024},{l-.08,w-.11,.024},c);
    main.Append(g,p,yaw);
    solid.Box(p+Up*(h*.5),{l,w,h},0,yaw);
}
void Works::Drum(Vec p,Color enamel,double yaw)
{
    main.Tube(p,p+Up*.908,.317,enamel,10);
    for(double z:{.029,.313,.607,.897}) main.Tube(p+Up*(z-.018),p+Up*(z+.018),.338,Iron,10);
    main.Tube(p+Up*.708,p+Up*.781,.32,0xd3b67d,10);
    const Vec plug=p+Direction(.45+yaw)*.201;
    main.Tube(plug+Up*.907,plug+Up*.933,.047,Tar,7);
    solid.Tube(p,p+Up*.918,.333,0,8);
}
void Works::Spool(Vec p,double yaw,double scale)
{
    Mesh g;
    const Vec c=Up*.767;
    g.Tube(c-East*.53,c+East*.53,.55,0x363941,12);
    for (int i=-5;i<=5;++i) g.Hoop(c+East*(i*.091),East,.563,.043,0x2f373d,12);
    for(double s:{-1.,1.})
    {
        g.Tube(c+East*(.525*s),c+East*(.625*s),.777,0xac7649,12);
        g.Tube(c+East*(.622*s),c+East*(.65*s),.192,Iron,7);
        for (int i=0;i<6;i++)
        {
            const Vec a=c+East*(.649*s)+Vec{.48*std::cos(i*Pi/3.),0,.48*std::sin(i*Pi/3.)};
            g.Tube(a-East*(s*.054),a,.043,Iron,6);
        }
    }
    main.Append(g,p,yaw,scale);
    solid.Box(p+Up*(.745*scale),{1.48*scale,1.25*scale,1.49*scale},0,yaw);
}

void Works::BuildYard()
{
    // Rail apron. The two cutouts on its west edge are full-width stairwells.
    const double z=-.184;
    const Vec pit={-9.87,2.31,-.004};
    constexpr double half=1.72;
    const auto apron=[&](double x1,double x2,double y1,double y2) {
        Mass({(x1+x2)*.5,(y1+y2)*.5,z},{x2-x1,y2-y1,.36},0x665f56);
    };
    apron(-16.5,pit.x-half,-34.,34.);
    apron(pit.x+half,-8.,-34.,34.);
    apron(pit.x-half,pit.x+half,-34.,pit.y-half);
    apron(pit.x-half,pit.x+half,pit.y+half,34.);
    ShellPit(pit,half,0x665f56);
    Mass({-21.75,0,z},{2.50,68.,.36},0x605950);
    for(double s:{-1.,1.})
        Mass({CellarX,s*25.75,z},{4.,16.5,.36},0x695f52);
    // Cart ruts and ballast. Keep the sleepers flush with the solid surface.
    constexpr double line=-12.835;
    for(int i=-49;i<50;++i)
    {
        const double y=i*.683;
        main.Box({line+rng.Range(-.13,.13),y,.018},{2.54,.259,.041},Tint(0x58453a,rng.Range(.84,1.09)),rng.Range(-.02,.02));
        for(double s:{-1.,1.})
            main.Box({line+.791*s,y,.047},{.292,.215,.044},0x4e4341);
        for(int j=0;j<6;++j)
        {
            const double x=line+rng.Range(-2.05,2.05);
            const double r=rng.Range(.028,.12);
            main.Stone({x,y+rng.Range(-.25,.25),.023},{r,r*.69,r*.37},Tint(StoneGrey,rng.Range(.51,1.14)),rng,4);
        }
    }
    for(double s:{-1.,1.})
    {
        const double x=line+.791*s;
        main.Box({x,0.,.067},{.142,68.,.044},0x663e2e);
        main.Box({x,0.,.094},{.067,68.,.066},0x483f39);
        main.Box({x,0.,.132},{.109,68.,.041},0x898783);
    }
    const auto wagon=[&](double y,double len,Color c)
    {
        const Vec a={line,y,0.};
        const double end=len*.5;
        main.Box(a+Up*1.588,{2.75,len,1.544},Tint(c,.88));
        solid.Box(a+Up*1.18,{2.75,len,2.36},0);
        main.Box(a+Up*.777,{2.83,len+.11,.294},Tar);
        for(double s:{-1.,1.})
        {
            const Vec edge=a+North*(s*1.394);
            for(int i=0;i<6;i++)
                main.Box(edge+Up*(1.051+i*.239),{.051,len-.026,.218},Tint(c,rng.Range(.83,1.097)));
            main.Box(edge+Up*2.353,{.137,len+.12,.14},Tint(c,1.11));
            for(int j=0;j<=6;++j)
            {
                const Vec upright=edge+East*(len*j/6.-end)+North*(.041*s);
                main.Box(upright+Up*1.568,{.096,.118,1.613},0x542f29);
                for(double h:{1.,2.13}) main.Tube(upright+Up*h,upright+Up*h+North*(.078*s),.034,Iron,6);
            }
            const Vec face=a+East*(s*(end+.034));
            main.Box(face+Up*1.591,{2.73,.081,1.423},c);
            for(double x:{-1.33,0.,1.33}) main.Box(face+Vec{x,.06*s,1.613},{.11,.092,1.501},Iron);
            for(double x:{-.79,.79})
            {
                const Vec buffer=face+Vec{x,0,.768};
                main.Tube(buffer,buffer+East*(s*.351),.09,Iron,8);
                main.Tube(buffer+East*(s*.331),buffer+East*(s*.399),.19,Tar,8);
            }
            for(double w:{-1.,1.}) for(double d:{1.06,2.01})
            {
                const Vec wheel=a+Vec{0,w*(end-d),.51};
                main.Tube(wheel+North*(s*.718),wheel+North*(s*1.057),.42,Tar,10);
                main.Tube(wheel+North*(s*1.057),wheel+North*(s*1.16),.21,Metal,9);
                main.Box(wheel+North*(s*1.207),{.19,.33,.35},Iron);
            }
            const Vec sign=edge+North*(s*.105)+Up*1.62;
            main.Box(sign,{.016,.971,.491},Tint(c,.78));
            main.Lettering(sign+North*(s*.018)-Up*.136,North*s,"742",.272,Paper);
        }
        for(int j=0;j<9;++j) main.Stone(a+Vec{rng.Range(-.79,.79),rng.Range(-end+.89,end-.89),2.31},
            {.53,.84,rng.Range(.19,.66)},0x384048,rng,6);
    };
    wagon(10.94,10.14,0x854033);
    wagon(-22.45,8.29,0x4a5852);

    // A patched perimeter with bricked-in sidings and angled ruin silhouettes.
    // Breaches from the sidings to the mill, on both sides of the cellar.
    const double spans[][2]={{-34.,-32.51},{-27.58,-21.8},{-16.9,-5.8},{-1.64,1.77},{5.74,16.43},{21.59,27.58},{32.51,34.}};
    for(const auto& span:spans) Wall({-22.95,span[0],0},{-22.95,span[1],0},.59,2.22,Brick);
    for(int j=-4;j<=4;++j)
    {
        const double y=std::abs(j)==4?std::copysign(27.54,double(j)):7.47*j;
        const double h=rng.Range(2.74,5.11);
        Mass({-22.89,y,h*.5},{.968,1.029,h},0x874936);
        main.Box({-22.89,y,h},{1.06,1.15,.219},StoneGrey);
        if(j==-4 || j==3)
            Broken({-22.92,y,2.22},{-22.92,y+5.04,2.22},.546,3.68,.13,Brick);
    }
    for(double s:{-1.,1.})
    {
        // Keep both exits usable. The original end pier blocked the
        // north edge of each new guard room on the works map.
        Mass({-22.905,s*32.59,1.61},{.892,.918,3.22},Brick);
        Mass({-22.921,s*30.04,2.763},{.535,5.41,.25},Iron);
        for(double lip:{2.628,2.897})
            main.Box({-22.921,s*30.04,lip},{.68,5.33,.072},Metal);
        main.Box({-23.222,s*30.04,2.781},{.079,2.38,.44},Tar);
        main.Lettering({-23.267,s*30.04,2.641},-North,s<0.?"01":"02",.283,Gold);
        Wall({-23.,s*33.97,0},{-8.,s*33.97,0},.69,2.14,Burnt);
        Broken({-22.,s*33.97,2.14},{-10.,s*33.97,2.14},.6,.55,3.28,Brick);
        const Vec p={-21.5,s*18.63,0};
        Crate(p,1.64,1.59,1.28,.17);
        Crate(p+Up*1.28,1.1,.87,.761,.032);
        Spool({-17.97,s*23.3,0},.59,1.28);
        Crate({-9.781,s*21.7,0},1.95,1.53,1.64,-.11);
        Rubble({-10.45,s*30.,0},2.2,1.23,51);
        Rubble({-19.15,s*30.4,0},2.8,1.46,48);
        for(double y:{5.,20.,31.})
        {
            const Vec pole={-21.63,s*y,0};
            Mass(pole+Up*3.84,{.188,.188,7.68},0x67452e);
            main.Box(pole+Up*7.13,{2.02,.157,.139},0x574335);
            for(double k:{-.85,-.39,.39,.85}) main.Tube(pole+Vec{k,0,7.14},pole+Vec{k,0,7.45},.067,0x516062,6);
            if(y==31.) continue;
            for(double k:{-.85,-.39,.85}) for(int j=0;j<6;j++)
            {
                const auto pt=[&](double t){ return pole+Vec{k,s*t*(y==5.?15.:11.),7.39-t*(1.-t)*(2.6+k)}; };
                main.Beam(pt(j/6.),pt((j+1)/6.),.021,.021,Tar);
            }
        }
    }
    for(double k:{-.85,-.39,.85})
        for(int j=0;j<6;++j)
        {
            auto pt=[&](double t){return Vec{-21.63+k,-5.+10.*t,7.39-t*(1.-t)*1.91};};
            main.Beam(pt(j/6.),pt((j+1)/6.),.018,.018,Tar);
        }
    Crate({-9.19,-5.92,0},1.43,1.96,1.44,-.12);
    Crate({-9.16,-5.63,1.44},1.06,1.271,.844,.026);
    Crate({-10.034,-4.37,0},1.32,1.19,1.08,.23);
    Spool({-9.824,6.21,0},-.39,.93);
    Crate({-17.731,4.395,0},1.55,2.1,1.2,.021);
    Drum({-17.091,2.88,0},Teal);
    Spool({-17.9,-5.67,0},1.45,.87);
    Rubble({-20.48,-2.51,0},1.64,.53);
    for(int i=0;i<254;++i)
    {
        const Vec root={i%2?-21.28:-9.88,rng.Range(-32.,32.),.012};
        if(root.x>-18. && std::abs(root.y)<4.92) continue;
        for(int j=0;j<8;j++)
        {
            const Vec a=root+Direction(rng.Unit()*2.*Pi)*rng.Range(.0,.81);
            const Vec b=a+Direction(rng.Unit()*2.*Pi)*.046;
            const Vec tip=(a+b)*.5+Vec{.07,rng.Range(-.07,.114),rng.Range(.095,.51)};
            const Color c=Mix(0x564d38,0x9d8453,rng.Unit());
            main.Tri(a,b,tip,c);
            main.Tri(b,a,tip,c);
        }
    }
}
}
