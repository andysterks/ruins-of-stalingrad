#include "Art/Works.h"

namespace Volga
{
void Works::Cable(Vec a,Vec b,double sag)
{
    auto point=[=](double t){return a+(b-a)*t-Up*(sag*4.*t*(1.-t));};
    for(int j=0;j<12;++j) main.Beam(point(j/12.),point((j+1)/12.),.023,.023,Tar);
}
void Works::Truss(Vec a,Vec b,double rise,int count,Color c)
{
    const Vec d=(b-a)*(1./count);
    main.Beam(a,b,.176,.154,c);
    main.Beam(a+Up*rise,b+Up*rise,.2,.163,Tint(c,1.08));
    for(int i=0;i<count;++i)
    {
        const Vec p=a+d*i;
        main.Beam(p,p+Up*rise,.076,.091,c);
        main.Beam(p+Up*((i%2)*rise),p+d+Up*((1-i%2)*rise),.102,.105,c);
        main.Box(p+Up*.07,{.224,.233,.27},Tint(c,.87));
    }
    main.Beam(b,b+Up*rise,.1,.11,c);
}
void Works::Stair(Vec from,Vec along,double rise,double run,double width,Color cap)
{
    const int n=int(std::ceil(rise/.183));
    const Vec r=along.Right();
    const double yaw=std::atan2(along.y,along.x);
    const double step=run/n,h=rise/n;
    for(int i=0;i<n;++i)
    {
        const Vec p=from+along*(step*(i+.5))+Up*(h*(i+1));
        // End caps have a separate reveal. No coplanar front faces.
        main.Box(p-Up*.047,{step-.008,width,.094},Tint(0x656564,rng.Range(.87,1.07)),yaw);
        main.Box(p-along*(step*.5+.009)-Up*.019,{.028,width-.04,.044},cap,yaw);
        solid.Box(p-Up*(h*.5),{step+.0003,width,h},0,yaw);
    }
    const Vec top=from+along*run+Up*rise;
    for(double side:{-1.,1.})
    {
        const Vec o=r*((width*.5-.067)*side);
        main.Beam(from+o-Up*.07,top+o-Up*.07,.122,.28,Iron);
        Rail(from+o+Up*.126,top+o+Up*.085,.94);
    }
}
void Works::Precinct(Color paving,Color edge,bool river)
{
    const auto& map=Block(district);
    const double half=map.depth,l=map.west,h=map.east;
    pavement[0]=Mark();
    Mass({(l+h)*.5,0,-.22},{h-l,2.*half,.44},paving);
    chips[0]=pavement[1]=Mark();
    // Aggregate patches, chipped paving and gutters. Most of this geometry
    // is well below a boot sole and has no pawn collision.
    for(int i=0;i<394;++i)
    {
        const Vec p{rng.Range(l+.4,h-.4),rng.Range(-half+.4,half-.4),.0011+rng.Range(0.,.0021)};
        const double extent=rng.Range(.17,1.34);
        const Vec u=Direction(rng.Range(-.24,.24))*extent;
        const Vec v=u.Right()*rng.Range(.08,.62);
        const auto c=Tint(paving,rng.Range(.86,1.095));
        main.Quad(p-u,p+u*.79-v*.25,p+u+v*.61,p-u*.46+v,c);
        if(i%4==0)
            for(int j=0;j<5;++j)
                main.Stone(p+u*rng.Range(-.67,.68)+v*rng.Unit(),{.16,.112,rng.Range(.048,.117)},Mix(c,Brick,rng.Unit()),rng,5);
    }
    chips[1]=Mark();
    for(double sign:{-1.,1.})
    {
        Wall({l,sign*half,0},{h,sign*half,0},.62,2.9,edge);
        for(int i=0;i<7;++i)
        {
            const Vec a={l+(h-l)*i/7.,sign*half,2.9};
            Broken(a,a+North*((h-l)/7.),.58,rng.Range(.26,5.5),rng.Range(.24,4.7),Mix(edge,Brick,.31));
        }
        if(sign>0. && river) continue;
        const double x=sign<0.?l:h;
        Wall({x,-half,0},{x,half,0},.65,2.72,edge);
        for(int i=-5;i<5;++i)
        {
            const double y=half*i/5.;
            const Vec p{x,y,0};
            const double height=rng.Range(3.26,5.23);
            main.Box(p+Up*(height*.5),{.953,.932,height},Tint(edge,.94));
            main.Box(p+Up*height,{1.07,1.11,.19},Lintel);
            if(i%3) Broken(p+Up*2.72,p+East*7.7+Up*2.72,.53,rng.Range(.23,3.6),rng.Range(.18,3.6),edge);
            if(i%2) Rubble(p-North*(sign*.81)+East*2.,1.82,.951,30);
        }
    }
}
void Works::Shelter(int team)
{
    const Vec base=Block(district).Home(team);
    const Vec dir=team?East*-1.:East;
    auto pos=[&](double x,double y,double z=0.){return base+North*x+dir*y+Up*z;};
    const Color c=team?0x834b3e:0x535e60;
    Wall(pos(-3.53,2.8),pos(3.53,2.8),.44,3.13,c);
    Wall(pos(-4.36,-3.28),pos(4.36,-3.28),.49,3.04,0x605751);
    // Three protected pads and two exits. A second set of offset walls
    // blocks sight through the lateral doors from the long streets.
    Mass(pos(0,-.2,3.21),{9.4,6.65,.31},0x49494c);
    for(double s:{-1.,1.})
    {
        Wall(pos(s*4.12,-3.15),pos(s*4.12,-.94),.34,3.08,c);
        Wall(pos(s*5.025,.98),pos(s*5.025,4.87),.36,2.92,c);
        main.Box(pos(s*4.14,2.61,1.52),{.163,.173,3.14},Iron);
        solid.Box(pos(s*4.14,2.61,1.52),{.17,.18,3.14},0);
        main.Box(pos(s*4.12,.07,2.94),{.21,6.61,.273},Iron);
        Crate(pos(s*3.05,-2.42),1.15,.99,1.08,.04*s);
        Crate(pos(s*3.05,-2.4,1.08),.97,.8,.67,.19*s);
        main.Box(pos(s*2.81,2.55,1.48),{1.01,.056,.74},Tar);
        main.Lettering(pos(s*2.81,2.514,1.278),dir*-1.,((s>0.)!=bool(team))?"<":">",.405,Paper);
        // Painted doors, worn thresholds and warm work lamps stand out
        // from the colder yard and face the players' initial line of travel.
        const Vec jamb=pos(s*4.06,-.819,1.4);
        main.Box(jamb,{.39,.169,2.79},Iron);
        main.Box(jamb-North*(s*.218),{.07,.177,1.94},Gold);
        for(int n=-2;n<=2;++n)main.Box(jamb-North*(s*.262)+Up*(n*.388),{.037,.189,.155},Tar);
        const auto light=pos(s*4.093,.541,2.791);
        main.Box(light,{.38,2.98,.169},Iron);
        main.Box(light-Up*.107,{.328,.875,.08},Tar);
        glow.Box(light-Up*.161,{.194,.579,.051},0xf5c579);
        lights.push_back({light-Up*.335,0xffce8f,93.f,3.31f});
        for(int i=0;i<3;++i)
        {
            const auto v=pos(s*(2.96+.423*i),.224,.022);
            for(double k:{-1.,1.})
                main.Beam(v+dir*(k*.341),v+North*(s*.214),.086,.009,0xb58a41);
        }
        const Vec sill=pos(s*4.13,.42,.015);
        main.Box(sill,{.281,2.37,.032},Metal);
        for(int n=-2;n<=2;++n)
            main.Box(sill+dir*(n*.407)+Up*.023,{.178,.043,.019},Iron);
        main.Box(pos(s*4.83,2.89,1.379),{.073,3.739,.242},team?0x963d33:0x315d6c);
        main.Box(pos(s*5.22,2.89,1.379),{.073,3.739,.242},team?0x963d33:0x315d6c);
    }
    for(int i=-3;i<=3;++i)
        main.Box(pos(i*1.42,0.,3.409),{.095,6.46,.124},Metal);
    // Front and back identification is consistent across the five districts.
    for(double sign:{-1.,1.})
    {
        main.Box(pos(0,2.8+sign*.25,1.69),{3.29,.12,1.21},Tar);
        main.Box(pos(0,2.8+sign*.32,1.69),{3.08,.039,1.017},team?0x953e2a:0x305365);
        main.Lettering(pos(0,2.8+sign*.35,1.382),dir*sign,team?"02":"01",.62,Paper);
        for(double x:{-1.13,1.13}) main.Box(pos(x,2.8+sign*.352,1.712),{.48,.038,.079},Paper);
    }
    Lamp(pos(0.,-.2,3.05),.31,340.f,4.3f);
    // A staffed-looking dispatch desk at the front, clear of the spawn.
    const Vec box=Block(district).Desk(team)-dir*1.19;
    Mass(box+Up*.475,{2.07,.92,.95},c);
    main.Box(box+Up*.982,{2.23,.98,.082},Dust);
    main.Box(box+Up*1.118-North*.46,{.57,.45,.198},0x374135);
    main.Tube(box+Up*1.168-North*.66,box+Up*2.655-North*.66,.018,Tar,6);
    main.Box(box+Up*1.215-North*.46,{.44,.101,.055},Tar);
    main.Box(box+Up*1.036+North*.41,{.6,.38,.028},Paper,.17);
    main.Box(box+Up*1.053+North*.41,{.38,.23,.015},Lintel,-.23);
    const Vec strut=box-North*1.05;
    main.Tube(strut,strut+Up*3.47,.058,Iron,7);
    main.Box(strut+Up*3.03+North*.74,{1.48,.039,.79},team?0x983827:0x325f75);
    for(double s:{-1.,1.})
        main.Lettering(strut+Up*2.83+North*.74+East*(s*.027),East*s,team?"02":"01",.407,Paper);
}
void Works::Barricade(Vec p,double yaw,double size,Color wood)
{
    const Vec d=Direction(yaw),side=d.Right();
    for(int i=0;i<3;++i)
    {
        const Vec a=p+d*(size*(i*.5-.5));
        main.Box(a+Up*.72,{.172,.21,1.44},wood,yaw);
        main.Beam(a+Up*1.14,a+side*1.06,.092,.128,wood);
    }
    const int count=int(std::ceil(size/.87));
    for(int j=0;j<5;++j) for(int i=0;i<count;++i)
    {
        const double w=size/count;
        Vec q=p+d*((i+.5-.5*count)*w+(j%2?.087:-.037))+Up*(.137+j*.254)-side*.268;
        q=q+side*rng.Range(-.05,.05);
        main.Block(q,{w+.024,.496,.279},.091,Tint(0x928165,rng.Range(.79,1.09)),yaw+rng.Range(-.08,.08));
    }
    solid.Box(p+Up*.647-side*.21,{size+.14,.63,1.294},0,yaw);
}
void Works::Lantern(Vec foot,double yaw,bool lit)
{
    const Vec f=Direction(yaw);
    const Vec top=foot+Up*5.43;
    main.Tube(foot,top,.095,Iron,9,.071);
    main.Tube(foot,foot+Up*.63,.221,0x354242,8,.142);
    for(double z:{.28,.6,3.99,4.42,5.3}) main.Tube(foot+Up*z,foot+Up*(z+.074),.14,Metal,8);
    main.Tube(top,top+Up*.22,.12,Iron,7,0.);
    solid.Tube(foot,top,.12,0,7);
    const Vec end=top+f*1.28-Up*.41;
    main.Beam(top,end,.09,.103,Iron);
    main.Beam(top-Up*1.09,end-f*.36+Up*.103,.06,.071,Iron);
    if(lit) Lamp(end,.18,630.f,6.46f);
    else main.Tube(end-Up*.22,end,.258,Iron,8,.08);
}
void Works::Tree(Vec foot,double scale)
{
    const auto trunk=foot+Up*(4.21*scale)+Direction(rng.Unit()*Pi*2.)*.24;
    main.Tube(foot,trunk,.248*scale,0x4d4138,8,.098*scale);
    solid.Tube(foot,trunk,.202*scale,0,7,.09*scale);
    for(int i=0;i<10;++i)
    {
        const Vec a=foot+(trunk-foot)*(.42+i*.061);
        const Vec f=Direction(i*2.41+.12);
        const Vec b=a+(f*rng.Range(.67,1.34)+Up*rng.Range(.66,2.31))*scale;
        main.Tube(a,b,.082*scale,0x483e33,6,.039*scale);
        for(int j=0;j<3;++j)
        {
            const Vec twig=a+(b-a)*(.51+.24*j);
            const Vec tip=twig+(f*.47+Up*rng.Range(.35,1.62)+f.Right()*rng.Range(-.74,.72))*scale;
            main.Tube(twig,tip,.045*scale,0x3c3532,5,.014*scale);
            main.Tube((twig+tip)*.5,tip-f*.37+Up*.15,.022*scale,0x443933,5,.005);
        }
    }
}
void Works::Track(Vec from,Vec to,double gauge)
{
    const Vec d=Unit(to-from),r=d.Right();
    const int n=int((to-from).Length()/.68);
    for(int i=0;i<n;++i)
    {
        const Vec c=from+d*(.33+.68*i);
        main.Beam(c-r*1.27-Up*.024,c+r*1.27-Up*.024,.227,.122,Tint(0x594f45,rng.Range(.78,1.16)));
    }
    for(double s:{-.5,.5})
    {
        const Vec o=r*(s*gauge);
        main.Beam(from+o+Up*.067,to+o+Up*.067,.091,.117,Iron);
        main.Beam(from+o+Up*.126,to+o+Up*.126,.112,.029,Metal);
    }
}
}
