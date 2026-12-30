#include "Art/Works.h"

namespace Volga
{
void Works::BuildElevator()
{
    Precinct(0x807466,0x836b57);
    // Paired banks frame a cross-court and a raised belt gallery. Every
    // storage cylinder has a polygonal footprint shared with navigation.
    const auto silo=[&](Vec p,double height,int number)
    {
        const double radius=3.185;
        const auto c=Tint(0xb2a796,rng.Range(.83,1.02));
        main.Tube(p,p+Up*height,radius,c,20);
        solid.Tube(p,p+Up*height,radius,0,20);
        for(double band:{.41,2.36,7.63,13.04,18.4,height-.31})
        {
            if(band>=height) continue;
            main.Tube(p+Up*band,p+Up*(band+.159),radius+.067,Mix(c,Iron,.378),20);
        }
        main.Tube(p,p+Up*1.54,radius+.042,0x857464,20);
        main.Tube(p+Up*(height-1.15),p+Up*(height-.42),radius+.049,0x914e39,20);
        main.Tube(p+Up*height,p+Up*(height+1.52),radius+.115,Metal,20,.52);
        main.Tube(p+Up*(height+1.2),p+Up*(height+2.11),.6,Iron,9);
        const Vec f=North*(p.x>0.?-1.:1.);
        // Tangent panel, not a floating decal across the curved wall.
        const auto sign=p+f*(radius+.008)+Up*4.86;
        main.Box(sign,{.11,1.887,1.49},Tint(c,.61));
        const char* labels[]={"01","02","03","04","05","06","07","08"};
        main.Lettering(sign+f*.07-Up*.389,f,labels[number%8],.813,Paper);
        for(int j=0;j<20;j++)
        {
            if(j%4==0) continue;
            const Vec a=Direction(2.*Pi*j/20.),b=Direction(2.*Pi*(j+1)/20.);
            const double top=rng.Range(6.1,height-.85);
            const auto q=p+(a*.423+b*.577)*(radius+.013)+Up*top;
            const auto r=(a-b)*rng.Range(.29,1.26);
            main.Tri(q-r,q+r,q-Up*rng.Range(.74,5.52),Tint(c,rng.Range(.817,.95)));
        }
        main.Tube(p+f*3.263+East*1.043,p+f*3.263+East*1.043+Up*(height-.41),.147,Iron,8);
    };
    const auto sacks=[&](Vec p,int width,int layers,double yaw)
    {
        const Vec dir=Direction(yaw);
        for(int level=0;level<layers;++level)
        {
            for(int k=0;k<width;k++)
            {
                const Vec s=p+dir*((k-.5*(width-1))*.77+(level%2?.078:-.064))+Up*(level*.351+.192);
                const double angle=yaw+rng.Range(-.13,.13);
                main.Block(s,{.794,.692,.392},.131,Tint(0xb69c73,rng.Range(.85,1.1)),angle);
                main.Beam(s+dir*.327+Up*.046,s+dir*.482+Up*.108,.075,.123,0x7e6947);
                for(double j:{-.3,.3}) main.Box(s+dir*j,{.034,.709,.316},0x69594b,angle);
            }
        }
        solid.Box(p+Up*(layers*.176),{width*.781,.704,layers*.352},0,yaw);
    };
    for(double side:{-1.,1.})
    {
        for(double sign:{-1.,1.})
        {
            const double x=side*8.93;
            for(int i=0;i<3;++i)
            {
                const Vec c={x,sign*(6.67+i*6.46),0.};
                silo(c,side>0.?23.78:21.28,(side>0.?4:0)+(sign>0.?3-i:i));
            }
            const double h=side>0.?26.12:23.62;
            main.Box({x,sign*11.327,h},{3.31,22.62,2.341},0x886650);
            main.Box({x,sign*11.327,h+1.24},{3.713,22.66,.218},Iron);
            for(int i=0;i<17;++i) for(double s:{-1.,1.})
            {
                const Vec a={x+s*1.657,(i+.567)*1.31*sign,h+.169};
                main.Box(a,{.17,1.061,1.063},i%5==0?0x726054:0x383b38);
            }
            const Vec leg={side*12.56,sign*1.817,0};
            Mass(leg+Up*2.264,{.427,.413,4.529},Iron);
            main.Box(leg+Up*.491,{.81,.78,.981},StoneGrey);
            main.Beam(leg+Up*2.541,leg-North*(1.831*side)+Up*4.382,.18,.19,Metal);
            Crate({side*14.62,sign*11.22,0.},1.93,1.561,1.227,.553*sign);
            Tree({side*29.72,sign*32.46,0},1.54);
            Wall({side*4.782,sign*27.21,0},{side*11.25,sign*27.21,0},.495,1.679,Brick);
            Barricade({side*16.35,sign*31.76,0.},side*sign*.275,5.67);
            Rubble({side*12.32,sign*27.082,0.},2.48,1.28,41);
            Lantern({side*13.11,sign*24.12,0.},side>0.?Pi:0.,side*sign>0.);
            Cable({side*13.11,sign*24.12,5.42},{side*31.822,sign*18.26,8.19},1.253);
        }
        // Bagging shed and scales on opposite sides of the belt.
        const Vec c={side*23.7,0.,0.};
        for(double s:{-1.,1.})
        {
            const Vec a=c+East*(s*17.5);
            Broken(a-North*4.71,a+North*4.71,.49,1.13,3.76,Brick);
            Wall(a-North*4.436,a-North*4.436-East*(s*4.37),.512,2.09,Burnt);
            Rubble(a+North*3.19,2.53,.9,32);
            Spool(c+East*(s*21.41),.32*s,1.27);
            if(side>0.)
            {
                sacks(c+East*(s*6.94),6,4,.12*s);
                sacks(c+East*(s*7.791),4,3,.144*s);
                sacks(c+East*(s*12.75)-North*2.39,6,5,-.151*s);
                sacks(c+East*(s*13.6)-North*1.82,5,3,-.126*s);
            }
            else
            {
                Crate(c+East*(s*7.45),2.87,1.421,1.4,.192*s);
                Drum(c+East*(s*6.26),Teal);
                Machine(c+East*(s*11.03)-North*2.11,Pi*.5,true);
                Spool(c+East*(s*14.12)+North*.56,.419,1.29);
            }
        }
        for(int j=-2;j<=2;++j)
        {
            const Vec a=c+Vec{-5.12,j*8.,7.91},b=a+North*11.04;
            Truss(a,b,.95,8,0x55463d);
            for(Vec p:{a,b}) Mass(p-Up*3.976,{.361,.362,8.053},Iron);
            if(j<2)
            {
                for(int k=0;k<4;++k)
                {
                    if((j==0 || j==-1) && k+(side>0.?0.:1.)<2.) continue;
                    main.Box(a+Vec{1.375+k*2.75,4.,1.069},{2.742,7.981,.172},0x5a5348);
                }
                if(j==-2||j==1) Lamp(a+North*5.67,1.618,674.f,8.f);
            }
        }
    }
    // Elevated gallery. Stairs rise along the belt, leaving an open lane
    // underneath. The interrupted wall panels permit several sight lines.
    constexpr double top=4.58;
    Mass({0.,0.,top-.114},{30.53,3.747,.228},0x545551);
    for(double s:{-1.,1.})
    {
        Stair({s*23.3,0.,0.},North*(-s),top,8.035,2.181);
        for(double edge:{-1.,1.})
        {
            const double y=edge*1.812;
            Rail({0.,y,top},{15.22*s,y,top},1.061);
            for(int j=0;j<3;++j)
            {
                const Vec point={s*(2.56+j*5.06),y,top};
                if((j==0)==(s==edge)) continue;
                Mass(point+Up*.756,{3.81,.083,1.489},0x645349);
                for(int k=-5;k<=5;++k)
                    main.Box(point+Vec{.341*k,0,.748},{.049,.119,1.464},0x7c6353);
            }
            for(int i=1;i<=3;++i)
            {
                const Vec p={s*(5.022*i),y,top};
                Mass(p+Up*1.423,{.173,.162,2.876},Iron);
                main.Beam(p+Up*1.856,p+Up*2.834-East*edge,.082,.076,Iron);
            }
        }
        for(int k=0;k<4;++k)
        {
            if(k==1 && s>0.) continue;
            main.Box({s*(1.885+k*3.772),0.,top+2.893},{3.748,4.238,.167},0x6c625b);
        }
        Truss({0.,s*1.768,3.445},{s*15.4,s*1.768,3.445},.917,10,Iron);
        Truss({0.,-s*1.768,3.445},{s*15.4,-s*1.768,3.445},.917,10,Iron);
        sacks({s*6.4,-s*.97,top},3,3,.049);
        sacks({s*2.23,s*6.76,0.},4,4,.177);
        sacks({-s*2.24,s*13.41,0.},4,4,-.177);
        Crate({1.66*s,s*21.21,0},2.17,1.88,1.36,.167);
        Drum({.58*s,s*20.07,0},Rust);
        Barricade({s*29.27,s*3.51,0.},.12*s,5.15);
        Track({s*16.778,-45.71,0.},{s*16.778,45.71,0.});
    }
    Lamp({0.,0.,top+2.83},.301,345.f,4.31f);
    for(double s:{-1.,1.})
    {
        // Centrifuge gallery over the silo roofs.
        Truss({-10.,s*1.62,20.21},{10.,s*1.62,20.21},2.61,11,0x5c514b);
        main.Box({0.,s*1.72,24.12},{14.21,.173,2.51},0x8a755f);
        for(int i=-4;i<=4;++i)
            main.Box({i*1.46,s*1.85,24.75},{1.12,.15,.904},Iron);
    }
    main.Box({0.,0.,25.518},{15.044,4.166,.246},Metal);
    for(int j=0;j<3;++j)
    {
        const Vec t={-31.63,-22.+j*6.76,0.};
        Mass(t+Up*5.323,{1.12,1.062,10.68},Burnt);
        main.Tube(t+Up*10.63,t+Up*19.237,.477,Iron,10,.339);
        vents.push_back(t+Up*19.237);
    }
}
}
