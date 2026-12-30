#include "Art/Works.h"

namespace Volga
{
void Works::ShellPit(Vec p,double half,Color soil)
{
    // Replace a square of paving with a faceted bowl. The collision uses
    // the same rings as the visible pit, without the brick fragments.
    Random dust{510193};
    constexpr int sides=20;
    Vec ring[4][sides];
    for(int i=0;i<sides;++i)
    {
        const Vec n=Direction(i*Pi*2./sides);
        ring[0][i]=p+n*(half*.176*dust.Range(.86,1.14))-Up*.376;
        ring[1][i]=p+n*(half*.49*dust.Range(.93,1.07))-Up*dust.Range(.094,.155);
        ring[2][i]=p+n*(half*.724*dust.Range(.924,1.065))+Up*dust.Range(.067,.158);
        // Five subdivisions per edge, including the corners.
        const Vec edge=Direction((i+.5)*Pi*2./sides);
        ring[3][i]=p+edge*(half/std::max(std::abs(edge.x),std::abs(edge.y)));
    }
    const Color colors[]={0x53453f,0x705644,soil};
    for(int i=0;i<sides;++i)
    {
        const int j=(i+1)%sides;
        main.Tri(p-Up*.42,ring[0][i],ring[0][j],0x453c39);
        solid.Tri(p-Up*.42,ring[0][i],ring[0][j],0);
        for (int k=0;k<3;++k)
        {
            const Vec a=ring[k][i],b=ring[k+1][i],c=ring[k+1][j],d=ring[k][j];
            main.Tri(a,b,c,Tint(colors[k],dust.Range(.83,1.04)));
            main.Tri(a,c,d,Tint(colors[k],dust.Range(.84,1.02)));
            solid.Tri(a,b,c,0);
            solid.Tri(a,c,d,0);
        }
        const Vec q=ring[2][i];
        if(i%3!=0)
            main.Stone(q,{.27,.18,dust.Range(.073,.241)},Mix(0x847469,Brick,dust.Unit()),dust,5);
        if(i%4==0) main.Beam(q+Up*.062,q+(q-p)*.25+Up*.193,.265,.106,Tint(StoneGrey,.92));
    }
}

namespace
{
void Scorch(Mesh& g,Random& r,Vec p,Vec n,double size, Color dark, double ratio=1.)
{
    const Vec u=std::abs(n.z)>.9?North:n.Right();
    const Vec v=Cross(n,u);
    const int sides=11;
    double radii[sides];
    for(double& radius:radii) radius=size*r.Range(.54,1.38);
    const auto pos=[&](int i){ const double a=i*Pi*2./sides;return (u*std::cos(a)+v*(ratio*std::sin(a)))*radii[i]; };
    for(int i=0;i<sides;++i)
    {
        const Vec a=pos(i),b=pos((i+1)%sides);
        g.Tri(p,p+a,p+b,Tint(dark,r.Range(.976,1.044)));
    }
}
void Strike(Mesh& m,Random& r,Vec center,Vec n,double span)
{
    const Vec s=n.Right();
    for(int i=0;i<13;++i)
    {
        const double k=r.Range(-span,span),y=r.Range(-.18,.18);
        const Vec p=center+n*(.004+.0004*i)+Up*(y+k*.42)+s*k;
        const double size=r.Range(.029,.099);
        Scorch(m,r,p,n,size,0x804532);
        Scorch(m,r,p+n*.002,n,size*.63,0x493028);
    }
}
void Rag(Mesh& g,Random& r,Vec p,Vec side,double w,double h,Color c)
{
    // A torn strand caught in the steel, with a folded hem.
    const Vec n=side.Right();
    const auto v=[&](double t,double d) {
        return p+side*(w*t+.09*d)+n*(.09*std::sin(t*14.+d)+.16*d)-Up*(h*d);
    };
    for(int j=0;j<9;++j)
    {
        const double a=j/9.,b=(j+1)/9.;
        const double end=r.Range(.61,1.04);
        const Color col=Tint(c,r.Range(.87,1.08));
        const Vec l=v(a,0.),u=v(b,0.),q=v(a,end),t=v(b,end-r.Range(.0,.15));
        g.Quad(l,q,t,u,col);g.Quad(u,t,q,l,col);
    }
}
void FrayedCable(Mesh& g,Vec from,Vec to,double sag,double size= .014)
{
    const auto point=[&](double t){return from+(to-from)*t-Up*(4.*t*(1.-t)*sag);};
    for(int j=0;j<12;++j) g.Beam(point(j/12.),point((j+1)/12.),size,size,Tar);
}
}

void Works::BuildScars()
{
    Random r{4201001};
    // Distinct regions of abrasion stop short of producing a noisy surface.
    for(double s:{-1.,1.})
    {
        for(double x:{-6.58,4.83})
        {
            const Vec b{x,s*4.3,.014};
            Scorch(main,r,b,Up,.964,0x66554a,.76);
            for(int i=0;i<16;++i)
            {
                const Vec p=b+Direction(r.Unit()*Pi*2.)*r.Range(.68,1.39);
                const Color c=r.Unit()>.57?Brick:0x876c5b;
                main.Box(p+Up*.044,{r.Range(.104,.273),r.Range(.05,.137),.086},c,r.Unit()*Pi);
            }
            Strike(main,r,b-North*.444+Up*r.Range(1.73,2.603),North*-1.,.29);
            // Shattered plaster on the pier, graded with the fire staining.
            for(double t:{-1.,1.})
            {
                const Vec normal=North*t;
                const Vec base=b+normal*.433+Up*.824;
                for(int k=0;k<5;++k)
                {
                    const Vec q=base+normal*.001*k+East*(.168*k-.334);
                    const double z=r.Range(.12,.76);
                    const Vec a=q-East*.088,d=q+East*.088,b0=a+Up*z,c=d+Up*(z*.42);
                    main.Quad(a,b0,c,d,0x783d30);
                    main.Quad(a,d,c,b0,0x783d30);
                }
            }
        }
        // Former machine aisle markings and scored paving.
        for(int j=0;j<14;++j)
        {
            const Vec p={-7.611+j*1.013,3.026*s,.015};
            const double len=r.Range(.33,.97);
            if(j%6!=2)
            {
                main.Quad(p,p+North*len,p+North*len+East*.081,p+East*.081,0xc09964);
                main.Tri(p+East*.089,p+Vec{len*.37,.094,0},p+Vec{len*.26,.116,0},0xab8e69);
            }
        }
        // Loose roof members in the two end bays. Keep the side doors clear.
        const Vec floor={1.,s*19.93,.079};
        Rubble(floor,1.741,1.05,44);
        const Vec tip=floor+Vec{1.72,s*1.32,3.77};
        main.Beam(floor,tip,.195,.284,Iron);
        main.Beam(floor-East*.17,tip-East*.17,.121,.409,0x4d4440);
        solid.Beam(floor,tip,.297,.34,0);
        for(int i=0;i<5;++i)
        {
            const Vec p=floor+Vec{r.Range(-.6,1.43),s*r.Range(-.46,1.03),r.Range(.46,.86)};
            main.Beam(p,p+Vec{r.Range(.22,.92),s*.81,r.Range(.066,.36)},.466,.145,i%2?StoneGrey:0x6c574b);
        }
        // Occasional scuffs in the gallery.
        for(int i=0;i<14;++i)
        {
            const Vec p{r.Range(7.2,10.01),s*r.Range(2.,16.53),WalkZ+.019};
            const double rad=r.Range(.045,.34);
            Scorch(main,r,p,Up,rad,0x424d52,.65);
            main.Stone(p,{.12,.06,.075},r.Unit()>.5?Brick:0x695b52,r,4);
        }
        // A few dark metal patches and warm spill around the overhead crane.
        for(int i=0;i<41;++i)
        {
            const double k=r.Range(-3.84,3.82), h=r.Range(.016,.124);
            const Vec p={-3.091,k,r.Range(5.81,6.473)};
            main.Tri(p,p+East*h,p+East*(h*.32)+Up*h,0xa76929);
            main.Tri(p,p+East*(h*.32)+Up*h,p+East*h,0xa76929);
        }
    }

    for(int i=0;i<37;++i)
    {
        const Vec origin={r.Range(-7.32,6.85),r.Range(-20.31,20.31),.016};
        if(std::abs(origin.y)<2.45 && origin.x<-2.) continue;
        const double size=r.Range(.079,.69);
        const Color dirt=Mix(0x50453c,0x867467,r.Range(.24,.9));
        Scorch(main,r,origin,Up,size,dirt,r.Range(.5,1.5));
        for (int j=0;j<5;++j)
        {
            const Vec p=origin+Direction(r.Unit()*2.*Pi)*r.Range(.11,.791);
            main.Stone(p,{.081,.045,.029},Mix(0x4f4b48,0xc88e6c,r.Unit()),r,4);
        }
    }
    for(int i=0;i<18;i++)
    {
        const Vec origin={r.Range(-7.,6.),r.Range(-20.,20.),.018};
        Vec p=origin;
        const double yaw=r.Unit()*2.*Pi;
        for(int j=0;j<5;++j)
        {
            const Vec q=p+Direction(yaw+r.Range(-.48,.48))*r.Range(.13,.52);
            main.Beam(p,q,.011+.003*j,.004,0x594f48);
            if(j==2) main.Beam(q,q+Direction(yaw+1.4)*.33,.014,.003,0x594f48);
            p=q;
        }
    }
    // A leaning segment of the bombed-out south facade frames the entrance.
    const Vec lower={-8.26,4.34,.18}, upper={-7.52,9.67,6.38};
    main.Beam(lower,upper,.23,.37,0x4c3d37);
    for(double s:{-1.,1.})
        main.Beam(lower+North*(s*.16),upper+North*(s*.16),.082,.464,Iron);
    solid.Beam(lower,upper,.414,.454,0);
    Rubble({-8.16,4.43,0},1.046,.693,37);
    main.Beam({-8.34,-10.185,6.75},{-8.6,-4.69,4.53},.26,.31,Iron);
    main.Beam({-8.603,-4.69,4.53},{-8.891,-3.51,4.34},.096,.192,0x614333);
    main.Beam({-8.41,-6.89,7.39},{-8.65,-5.648,4.83},.14,.136,0x55413d);
    FrayedCable(main,{-8.261,-11.21,7.02},{-8.439,-4.76,4.642},2.12,.027);
    FrayedCable(main,{-8.436,-4.76,4.642},{-8.419,-4.1,2.718},.15,.023);
    FrayedCable(main,{-7.711,6.8,7.43},{1.429,6.8,7.48},2.71,.036);
    FrayedCable(main,{1.49,6.8,7.45},{9.94,6.8,6.7},1.77,.021);
    FrayedCable(main,{-7.702,-6.8,7.43},{4.91,-6.8,7.43},1.48,.019);
    FrayedCable(main,{-8.416,9.63,6.51},{-8.791,7.633,4.024},1.08,.018);
    Rag(main,r,{-8.67,-6.6,5.282},East,1.372,2.1,0x933b26);
    Rag(main,r,{6.89,-10.12,5.22},East,1.73,1.78,0x97322a);
    Rag(main,r,{6.89,7.7,5.22},East,1.125,1.136,0x823429);
    // Workshop signs and improvised sandbag walls, kept clear of the centre.
    main.Box({6.917,.0,3.83},{.106,4.65,1.098},0x334b51);
    for(double v:{-.46,.46}) main.Box({6.849,0,3.83+v},{.027,4.52,.038},0xcbaa69);
    main.Lettering({6.846,0,3.482},North*-1.,"UEX 3",.689,Paper);
    for(double side:{-1.,1.})
    {
        const Vec c={1.327,side*11.163,0};
        for (int k=0;k<3;++k)
            for (int j=0;j<4-(k%2);++j)
            {
                const Vec q=c+Vec{r.Range(-.065,.073),.68*(j-1.5+(k%2)*.5),.139+k*.222};
                main.Block(q,{.706,.48,.272},.115,Tint(0x967e55,r.Range(.82,1.17)),Pi*.5+r.Range(-.1,.1));
            }
        solid.Box(c+Up*.351,{.521,2.72,.702},0);
        const Vec p={-10.11,15.14*side,.018};
        for (int j=0;j<23;++j)
        {
            const Vec e=p+Vec{r.Range(-.99,1.299),r.Range(-1.769,1.43),0};
            main.Box(e+Up*.03,{r.Range(.118,.262),.094,.076},j%3?0x89432e:0x795c48,r.Range(.0,Pi));
        }
    }
    for (int j=0;j<32;++j)
    {
        const Vec p={r.Range(-11.5,-7.98),r.Range(-4.27,.537),.005};
        main.Stone(p,{.085,.063,.046},Mix(Brick,StoneGrey,r.Unit()),r,4);
    }
    for (int j=0;j<6;++j)
    {
        const Vec p={r.Range(-5.36,-3.1),r.Range(-1.88,1.63),.019+j*.001};
        main.Box(p,{.139,.246,.002},Tint(0xc3ad89,r.Range(.71,1.05)),r.Range(-.84,1.3));
    }
}
}
