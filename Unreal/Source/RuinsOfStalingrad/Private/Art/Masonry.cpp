#include "Art/Works.h"
#include "Art/Weathering.h"

namespace Volga
{
void Works::Build(int id)
{
    district=std::clamp(id,0,int(DistrictCount)-1);
    switch(district)
    {
    case Tenements: BuildHouses();break;
    case Granary: BuildElevator();break;
    case Landing: BuildLanding();break;
    case Station: BuildStation();break;
    default:
        BuildHall();
        BuildGantry();
        BuildWings();
        BuildCellar();
        BuildYard();
        BuildScars();
        BuildFoundry();
        BuildPeople();
        break;
    }
    for(int i=0;i<2;++i) Shelter(i);
    BuildSky();
    Weathering(*this).Dress();
}

const char* Zone(Vec eye)
{
    if (eye.x<-23.2) return eye.x<-33.8?"Foundry":"Mill sidings";
    if (eye.x<-16.55 && eye.x>-20.45 && std::abs(eye.y)<17.7) return "Steam cellar";
    if (eye.x<-8.) return "Rail yard";
    if (eye.y<-21.9) return "Gatehouse";
    if (eye.y>21.9) return "Pump house";
    if (eye.x>-5.3 && eye.x<-.23 && eye.y<-9.6 && eye.y>-12.7) return "Uniform studies";
    if (eye.z>4.45 && (eye.x>5.9 || std::abs(std::abs(eye.y)-StairY)<1.35)) return "Gantry walk";
    return "Machine hall";
}

void Works::Wall(Vec a, Vec b,double width,double high,Color color)
{
    const double l=(b-a).Length();
    const Vec dir=Unit(b-a), n=dir.Right(), p=(a+b)*.5;
    const double yaw=std::atan2(dir.y,dir.x);
    Mass(p+Up*(high*.5), {l,width,high},color,yaw);
    if(high>.95)
    {
        const double foot=std::min(high*.20,.55);
        // Recess the ends and underside into the wall so the projecting
        // courses have their own visible faces at window reveals.
        main.Box(p+Up*(foot*.5+.006),{l-.02,width+.055,foot-.012},Mix(color,0x484448,.64),yaw);
        main.Box(p+Up*(foot+.045),{l-.026,width+.095,.095},Mix(color,StoneGrey,.5),yaw);
    }
    // Reserve each patch of brickwork once. Even a few overlapping chips
    // can flash next to the window as the player walks past.
    for(double sign:{-1.,1.})
    {
        struct Patch { double center, row, radius; };
        std::vector<Patch> placed;
        for(int i=0;i<int(l*high*1.0);++i)
        {
            const double y=rng.Range(.28,std::max(.29,l-.28)), z=double(int(rng.Unit()*high/.18))*.18+.085;
            if(z>high-.1 || l<.55) continue;
            const Vec c=a+dir*y+Up*z+n*((.5*width+.006)*sign);
            const Vec u=dir*(std::min(y,l-y)*rng.Range(.46,.92));
            const Vec dx=Unit(u)*std::min(u.Length(),.285), dz=Up*.079;
            const Color tint=Tint(color,rng.Range(.81,1.16));
            const double radius=dx.Length();
            if(std::any_of(placed.begin(),placed.end(),[&](Patch old){
                return z==old.row && std::abs(y-old.center)<old.radius+radius+.01;
            })) continue;
            placed.push_back({y,z,radius});
            main.Quad(c-dx-dz*sign,c-dx+dz*sign,c+dx+dz*sign,c+dx-dz*sign,tint);
        }
    }
}

void Works::Rail(Vec a,Vec b,double height,bool barrier)
{
    const int count=std::max(1,int(std::ceil((a-b).Length()/1.9)));
    const Vec d=b-a;
    for (int i=0;i<=count;i++)
    {
        const Vec p=a+d*(double(i)/count);
        main.Box(p+Up*(height*.5),{.06,.06,height},Iron);
        main.Box(p+Up*.09,{.1,.1,.18},Metal);
    }
    for (double v:{.48,1.}) main.Beam(a+Up*(height*v),b+Up*(height*v),.065,.055,v==1.?0xbc8843:Iron);
    main.Beam(a+Up*.07,b+Up*.07,.06,.14,Iron);
    if(barrier)
    {
        // Keep the collision thin and vertical even for a rising stair rail.
        const Vec o=Unit(d.Right())*.046, h=Up*height;
        for(double sign:{-1.,1.})
        {
            Vec l=sign<0.?a-o:b+o,r=sign<0.?b-o:a+o;
            solid.Quad(l,r,r+h,l+h,0);
        }
        solid.Quad(a-o+h,b-o+h,b+o+h,a+o+h,0);
        for (Vec q:{a,b}) solid.Box(q+h*.5,{.105,.105,height},0);
    }
}

void Works::Arch(Vec c,Vec normal,double half,double rise,double depth,Color color)
{
    const Vec side=normal.Right(), t=normal*(.5*depth);
    const int n=half>1.1?11:9;
    const auto edge=[&](int i,double w) { return c+side*(std::cos(Pi*i/n)*(half+w))+Up*(std::sin(Pi*i/n)*(rise+w)); };
    for(int i=0;i<n;++i)
    {
        const double outer=i==n/2?.32:.23;
        const Vec l=edge(i,0.),r=edge(i+1,0.),u=edge(i,outer),v=edge(i+1,outer);
        const auto co=Tint(color,i==n/2?1.24:rng.Range(.87,1.06));
        main.Quad(l+t,u+t,v+t,r+t,co);
        main.Quad(l-t,r-t,v-t,u-t,co);
        main.Quad(l-t,l+t,r+t,r-t,Tint(co,.83));
        main.Quad(u+t,u-t,v-t,v+t,co);
    }
}

void Works::Window(Vec c,Vec normal,double width,double height,double rise,bool glass)
{
    const Vec s=normal.Right(), p=c+Up*height;
    const double half=width*.5;
    const auto pos=[&](double y,double z){return c+s*y+Up*z;};
    const auto limit=[&](double y){return height+rise*std::sqrt(std::max(0.,1.-Square(y/half)));};
    // Project arch stones beyond even the wide gallery piers. The brick
    // spandrel behind them must not redraw the curved soffit.
    Arch(p,normal,half,rise,.815,0x804a3c);
    for(double y:{-half,half}) main.Beam(pos(y,.0),pos(y,height),.16,.16,Iron);
    main.Beam(pos(-half-.23,-.065),pos(half+.23,-.065),.76,.18,0xc09877);
    main.Beam(pos(-half-.14,height),pos(half+.14,height),.14,.1,Iron);
    const int panes=width>2.8?6:4;
    const int rows=std::max(2,int(height/.61));
    for (int i=1;i<panes;++i)
    {
        const double y=width*i/panes-half;
        main.Beam(pos(y,0),pos(y,limit(y)+.04),i==panes/2?.081:.042,.053,Iron);
    }
    for(int j=1;j<rows;++j) main.Beam(pos(-half,height*j/rows),pos(half,height*j/rows),.06,.05,Iron);
    if(glass)
    {
        for(int i=0;i<panes;++i)
            for(int j=0;j<rows;++j)
            {
                const auto tint=Mix(0x405965,0x95a8ae,rng.Range(.0,.68));
                const double a=width*i/panes-half,b=a+width/panes,lo=height*j/rows,hi=lo+height/rows;
                const Vec u=pos(a,lo), v=pos(b,lo), w=pos(b,hi), y=pos(a,hi);
                const Vec t=normal*.004;
                const auto effect=rng.Unit();
                if(effect<.20)
                {
                    main.Quad(u+t,v+t,w+t,y+t,tint);
                    main.Quad(y-t,w-t,v-t,u-t,tint);
                }
                else if(effect<.39)
                {
                    const Vec q=v+(w-v)*rng.Range(.3,.9);
                    main.Tri(u+t,v+t,q+t,tint);
                    main.Tri(q-t,v-t,u-t,tint);
                    main.Quad(u+t,q+t,q-t,u-t,Tint(tint,1.16));
                }
            }
    }
    // Spandrel above the crown. Use the exact same arc as the trim.
    for (int i=0;i<11;++i)
    {
        const double a=half*std::cos(Pi*i/11.),b=half*std::cos(Pi*(i+1)/11.);
        const Vec t=normal*.265;
        const Vec l=pos(a,limit(a)),r=pos(b,limit(b)),u=pos(a,height+rise+.32),v=pos(b,height+rise+.32);
        main.Quad(l+t,u+t,v+t,r+t,Brick);
        main.Quad(l-t,r-t,v-t,u-t,Brick);
    }
}
void Works::Broken(Vec a,Vec b,double width,double h0,double h1,Color color)
{
    const double l=(b-a).Length();
    const int n=std::max(2,int(l/.56));
    const Vec d=Unit(b-a);
    const double yaw=std::atan2(d.y,d.x);
    for(int i=0;i<n;++i)
    {
        const double t=(i+.5)/n;
        const Vec p=a+(b-a)*t;
        const double h=std::max(.2,.22*std::floor(((1.-t)*h0+t*h1+rng.Range(-.42,.35))/.22));
        Mass(p+Up*(h*.5),{l/n,width,h},Tint(color,rng.Range(.95,1.03)),yaw);
        const int marks=int(h/.8);
        for (int j=0;j<marks;++j)
        {
            const double level=.2+(j+.16+.68*rng.Unit())*(h-.4)/marks;
            main.Box(p+Up*level,{.38,width+.018,.17},Tint(color,rng.Range(.78,1.14)),yaw);
        }
        main.Box(p+Up*(h+.08),{l/n*.93,width*.95,.16},Mix(color,Dust,rng.Range(.13,.48)),yaw+rng.Range(-.08,.08));
        if(h>3. && rng.Unit()<.33)
            main.Beam(p+Up*h,p+Up*(h+rng.Range(.5,1.26))+d*rng.Range(-.23,.25),.04,.04,Iron);
    }
}
void Works::Lamp(Vec top,double drop,float power,float radius)
{
    const auto start=Mark();
    const Vec cap=top-Up*drop;
    main.Tube(top+Up*(collapseSite?.24:0.),cap,.018,Tar,5);
    main.Tube(cap-Up*.23,cap,.294,0x364547,9,.086);
    main.Tube(cap-Up*.25,cap-Up*.21,.31,Iron,9);
    glow.Tube(cap-Up*.27,cap-Up*.25,.269,0xffd77c,9);
    glow.Ellipsoid(cap-Up*.268,{.083,.083,.121},0xffdf92,7,4);
    if(collapseSite)pendants.push_back({{start,Mark()},lights.size()});
    lights.push_back({cap-Up*.48,0xffaf56,power,radius});
}
void Works::Rubble(Vec p,double r,double height,int count)
{
    const Color rubble[]={0x9d5035,0x6f4537,0x9b7259,0xb89b7a,0x8c735b,0x695951};
    for (int j=0;j<count;++j)
    {
        const Vec u=Direction(rng.Unit()*2.*Pi);
        const double f=rng.Range(.1,1.),h=height*(1.-f);
        const Vec loc=p+u*(r*f);
        const auto c=rubble[int(rng.Unit()*6)];
        if(j%3==0) main.Beam(loc+Up*(.035+h*.23),loc+u*(.32+.39*h)+Up*(.04+h*.54),.18+.2*h,.11+.11*h,c);
        else main.Stone(loc,{.12+.55*h,.074+.53*h,.07+h},c,rng,5);
    }
    if(collapseSite && height>=.69 && p.z<.1)
    {
        // Static street rubble gets the same walkable slopes as a fresh
        // breach. The stones decorate a continuous bank, never a vertical
        // collision box. Keep this stream independent of scenery placement.
        Random pile{uint32_t((p.x+60.)*127.+(p.y+52.)*8431.)|1u};
        constexpr int sides=14;
        std::array<Vec,sides> ring{};
        const auto facet=[&](Vec a,Vec b,Vec c)
        {
            main.Tri(a,b,c,Tint(0x785b4d,pile.Range(.78,1.15)));
            solid.Tri(a,b,c,0);
        };
        ring.fill(p+Up*(height*.71));
        for(int level=1;level<=4;++level)
        {
            std::array<Vec,sides> next{};
            const double t=level*.25;
            for(int n=0;n<sides;++n)
            {
                const double lift=height*.71*(1.-Smooth(.02,1.,t));
                const double z=level==4?-.022:lift*pile.Range(.951,1.043);
                next[n]=p+Direction(n*(2.*Pi/sides))*(r*.89*t*pile.Range(.965,1.035))+Up*z;
            }
            for(int n=0;n<sides;++n)
            {
                const int j=(n+1)%sides;
                facet(ring[n],next[n],next[j]);
                if(level>1)facet(ring[n],next[j],ring[j]);
            }
            ring=next;
        }
    }
    else if(height>.83)solid.Box(p+Up*height*.29,{r*.92,r*.96,height*.58},0);
}
}
