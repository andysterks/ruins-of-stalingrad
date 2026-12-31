#include "Art/Works.h"
#include "Play/Tram.h"

namespace Volga
{
// Facing flats. Windows and blast holes are real gaps through both shells.
// A continuous ground corridor runs crosswise, behind the front rooms.
void Works::BuildHouses()
{
    Precinct(0x71675f,0x765244);
    const double level=3.32;
    const auto loose=[&](auto create){
        const auto first=Mark();
        create();
        Loose(first);
    };
    for(double s:{-1.,1.})
    {
        flats[s>0.].shell[0]=Mark();
        const Color plaster=s>0.?0xad875d:0x914c3b;
        const Color trim=s>0.?0xbdb39f:0xb78766;
        const Color interior=s>0.?0x818371:0x788181;
        const Vec out=East*(-s);
        const auto at=[&](double x,double y,double z=0.){return Vec{x*s,y*s,z};};
        const auto across=[&](double x1,double x2,double y,double z,double rise,double thickness,Color col) {
            Mass(at((x1+x2)*.5,y,z+rise*.5),{x2-x1,thickness,rise},col);
        };
        const auto cabinet=[&](Vec p,double angle){
            Mass(p+Up*.79,{1.46,.484,1.58},0x553f31,angle);
            for(double y:{-.238,.238}) for(double z:{.19,.56,.93,1.3})
            {
                main.Box(p+RotateZ({0.,y,z},angle),{1.384,.055,.337},0x704f38,angle);
                for(double x:{-.41,.41}) main.Box(p+RotateZ({x,1.16*y,z},angle),{.152,.056,.045},Metal,angle);
            }
        };
        // Both ends of the front line have outside stairs, with a covered
        // landing. The low parapet can be used from a crouch.
        Mass(at(0.,17.84,level-.109),{37.68,10.921,.218},0x736453);
        for(double edge:{-1.,1.})
        {
            auto& outside=flats[s>0.].stairs[edge>0.];
            outside[0]=Mark();
            Stair(at(edge*16.62,29.32),out,level,6.,2.38,trim);
            Mass(at(edge*16.62,22.943,level-.109),{2.59,.766,.218},0x726459);
            outside[1]=Mark();
            loose([&](){ Crate(at(edge*14.21,27.76),1.56,1.258,1.47,.21); });
            loose([&](){ Rubble(at(edge*18.56,24.88),2.,.7,26); });
            Wall(at(edge*18.7,12.49),at(edge*18.7,15.67),.43,6.91,plaster);
            Wall(at(edge*18.7,19.19),at(edge*18.7,23.12),.43,7.53,plaster);
            Broken(at(edge*18.7,15.6,level),at(edge*18.7,19.16,level),.42,.63,1.41,plaster);
            Broken(at(edge*18.73,12.26,6.91),at(edge*18.73,15.72,6.91),.38,1.4,3.06,Burnt);
        }
        for(int floor=0;floor<3;++floor)
        {
            const double z=floor*level;
            for(int bay=-4;bay<=4;++bay)
            {
                const double x=4.16*bay;
                const bool breach=(bay==-3 && floor==1) || (floor==2 && (bay<-2 || bay==2));
                const bool door=(!floor && (bay==-3 || bay==0 || bay==3)) || (floor==1 && (bay==2 || bay==-1));
                if(breach)
                {
                    Broken(at(x-2.08,12.44,z),at(x+2.08,12.44,z),.455,1.54,.21,Burnt);
                    Rubble(at(x,13.01,z),1.52,.51,28);
                    continue;
                }
                const double wide=door?1.87:1.781;
                const double sill=door?.0:.845;
                const double lintel=door?2.64:2.59;
                for(double k:{-1.,1.})
                {
                    const double length=2.08-.5*wide;
                    const Vec p=at(x+k*(2.08-.5*length),12.44,z);
                    Mass(p+Up*(level*.5),{length,.471,level},Tint(plaster,rng.Range(.975,1.011)));
                    for(int j=0;j<4;++j)
                        main.Box(p+Vec{rng.Range(-.17,.17),-.238*s,.36+j*.794},{rng.Range(.3,.74),.025,.174},Tint(plaster,rng.Range(.8,1.11)));
                    main.Box(at(x+k*(wide*.5+.06),12.177,z+1.635+sill*.44),{.123,.154,lintel-sill+.13},trim);
                }
                if(!door)
                {
                    across(x-wide*.5,x+wide*.5,12.44,z,sill,.461,plaster);
                    main.Box(at(x,12.37,z+sill),{wide+.35,.716,.162},trim);
                    main.Box(at(x,12.363,z+2.29),{wide,.089,.068},0x473c33);
                    if((bay+floor+1)%3)
                        main.Box(at(x,12.38,z+1.61),{.066,.092,1.93},0x503f32);
                    if(floor==2)
                    {
                        main.Box(at(x,12.58,z+1.655),{wide,.073,1.79},0x303538);
                        for(double k:{-1.,1.})
                            main.Beam(at(x-.759,12.38,z+1.77-.54*k),at(x+.759,12.38,z+1.77+.54*k),.107,.125,Wood);
                    }
                }
                across(x-wide*.5,x+wide*.5,12.44,z+lintel,level-lintel,.465,plaster);
                main.Box(at(x,12.221,z+lintel+.098),{wide+.42,.371,.187},trim);
                main.Box(at(x,12.188,z+level-.137),{4.158,.345,.219},Tint(trim,.87));
                if(door && floor==1)
                {
                    Mass(at(x,11.575,z-.095),{4.26,1.74,.19},0x8c8274);
                    Rail(at(x-2.1,10.77,z),at(x+2.1,10.77,z),.982);
                    for(double k:{-1.,1.}) Rail(at(x+2.1*k,10.77,z),at(x+2.1*k,12.25,z),.982);
                }
                if(bay%2==0)
                {
                    main.Box(at(x-1.971,12.134,z+1.65),{.364,.314,level-.036},Tint(trim,.89));
                    main.Box(at(x-1.971,12.12,z+level-.157),{.531,.375,.282},trim);
                }
            }
        }
        for(int floor=0;floor<=1;++floor)
        {
            const double z=level*floor;
            for(double x:{-12.45,-4.15,4.15,12.45})
            {
                const double front=PartitionX(x,z);
                Wall(at(front,12.63,z),at(front,16.54,z),.278,3.116,interior);
                Wall(at(x,19.12,z),at(x,22.92,z),.281,3.146,interior);
                for(double k:{-.16,.16})
                    main.Box(at(front+k,14.45,z+.64),{.046,3.73,1.278},Mix(interior,Wood,.56));
            }
            for(double x:{-16.62,-8.31,0.,8.31,16.62})
            {
                const bool entry=(std::abs(x)>14. && floor==1) || (std::abs(x)<1. && !floor);
                const double gap=entry?2.64:2.11;
                for(double k:{-1.,1.})
                    Mass(at(x+k*(2.075+gap*.25),23.069,z+1.57),{4.15-gap*.5,.429,3.14},plaster);
                if(!entry) Mass(at(x,23.069,z+.442),{gap,.415,.884},plaster);
                Mass(at(x,23.069,z+2.83),{gap,.42,.613},plaster);
            }
            // Keep the window rooms open to the cross corridor.
            for(double x:{-8.48,8.19})
            {
                cabinet(at(x-1.51,16.33,z),.124);
                main.Box(at(x,15.65,z+.012),{3.381,2.46,.022},Tint(0x844939,floor?.854:.988),.033);
                main.Box(at(x,15.65,z+.027),{3.15,2.171,.015},0x564742,.033);
                Crate(at(x+1.85,20.38,z),1.631,1.281,1.19,.128);
                Wall(at(x-1.97,19.27,z),at(x+1.07,19.27,z),.289,2.8,interior);
                Lamp(at(x,15.48,z+3.02),.374,267.f,5.04f);
            }
            if(floor) Broken(at(-2.3,17.,z),at(1.6,17.,z),.32,1.88,.55,Brick);
            else Luggage(at(2.7,17.,z),.53,4);
        }
        // Top floor survives only as a scorched skyline.
        for(int k=-4;k<=4;++k)
        {
            const Vec p=at(k*4.16,12.47,9.96);
            if(k>-3 && k!=2) Broken(p-North*2.08,p+North*2.08,.47,.31,rng.Range(.3,2.46),Burnt);
            const double length=k==-3 || k==2?5.3:10.92;
            Mass(at(k*4.16,12.396+length*.5,6.506),{4.159,length,.22},0x584d47);
            const Vec a=at(k*4.16,12.41,6.613);
            if(k%2) main.Beam(a,a+Vec{.573,4.525*s,5.13},.182,.196,Iron);
            Broken(at(k*4.16-2.08,23.07,6.64),at(k*4.16+2.08,23.07,6.64),.413,rng.Range(.48,3.13),rng.Range(.22,2.61),Burnt);
        }
        // Hand-painted address plaque and a loose awning.
        main.Box(at(2.48,12.131,1.904),{1.261,.149,.851},0x274453);
        main.Lettering(at(2.48,12.04,1.697),out,s>0.?"16":"17",.429,Paper);
        Canopy(at(0.,12.08),North*(-s),3.94,0x624837);
        for(int k=-2;k<=2;++k)
        {
            Vec top=at(k*7.13,12.4,8.9);
            const double len=2.4+rng.Range(0.,1.8);
            main.Beam(top,top+Vec{.28*s,len*s,2.146},.13,.154,0x46382f);
        }
        flats[s>0.].shell[1]=Mark();
        for(double k:{-1.,1.})
        {
            loose([&](){ Rubble(at(k*8.38,11.49),2.32,1.25,53); });
            loose([&](){ Tree(at(k*13.41,7.48),1.316); });
            loose([&](){ Wall(at(k*18.78,6.46),at(k*22.38,6.46),.47,.892,0x806152); });
            loose([&](){ Tree(at(k*24.3,18.78),1.65); });
            loose([&](){ Rubble(at(k*20.56,17.06),2.97,.94,39); });
            loose([&](){ Broken(at(k*23.,15.62),at(k*28.,15.62),.59,.764,2.471,Brick); });
            loose([&](){ Barricade(at(k*9.37,31.12),-.37*k,4.18); });
            loose([&](){ Crate(at(k*3.34,27.6),1.911,2.321,1.43,.17*k); });
            loose([&](){ Tree(at(k*27.7,31.78),rng.Range(.97,1.44)); });
        }
    }
    rails[0]=Mark();
    Track({-31.76,3.42,0},{31.76,3.42,0});
    rails[1]=Mark();
    if(collapseSite)StreetCar();
    else Carriage(Tram::Centre,Tram::Angle,true);
    for(double x:{-28.,-11.,10.7,28.})
    {
        Lantern({x,6.67,0},-Pi*.5,x<12.);
        Cable({x,6.67,5.42},{x,-6.74,6.39},.61);
        Lantern({x,-6.74,0},Pi*.5,x>0.);
    }
    Cable({-31.1,3.42,6.57},{5.18,3.42,5.666},1.04);
    Cable({5.18,3.42,5.666},{31.33,3.42,6.18},.71);
    // A laundry line suspended across the smoking court.
    laundry[0]=Mark();
    for(int row=0;row<2;++row)
    {
        const Vec a={-14.41+row*1.6,-12.35,6.25};
        const Vec b={-10.1+row*1.34,12.36,6.39};
        Cable(a,b,1.49);
        for(int i=0;i<7;++i)
        {
            const double t=.2+.091*i;
            const Vec h=Unit(b-a)*rng.Range(.37,.792);
            const Vec p=a+(b-a)*t-Up*(1.49*4.*t*(1.-t));
            const Vec tail=p+Vec{.487,.078,-rng.Range(.47,1.479)};
            const Color fabric=Mix(0x624c48,0xc4b390,rng.Unit());
            main.Quad(p-h,p+h,tail+h*.83,tail-h*.85,fabric);
            main.Quad(tail-h*.85,tail+h*.83,p+h,p-h,Tint(fabric,.87));
        }
    }
    laundry[1]=Mark();
    {
        const auto first=Mark();
        Broken({-4.,-4.5,0},{-.6,-4.4,0},.62,1.43,.48,Brick);
        Rubble({-3.97,-4.7,0},2.1,.86,41);
        Loose(first);
    }
    loose([&](){ Barricade({16.,-1.5,0},-.23,4.83); });
    loose([&](){ Barricade({-17.4,1.64,0},.13,3.41); });
    loose([&](){ Crate({-8.2,3.59,0},2.46,2.081,1.43,.09); });
    loose([&](){ Drum({-9.18,2.27,0},Teal); });
    for(double s:{-1.,1.})
    {
        const Vec stand={s*25.65,-s*2.27,0};
        Canopy(stand,North*s,4.33,0x566358);
        Crate(stand+East*(s*.88),4.44,.912,1.126);
        Luggage(stand+East*(s*.864)+North*.37+Up*1.126,.26,2);
    }
    if(collapseSite)
    {
        // The tram interrupts the two approaches differently. Leave a matching
        // pair of garden wall remnants at each end of each house, with a gap
        // between the wall and the facade. Do not change Dispatch's routes.
        for(double end:{-1.,1.})for(bool red:{false,true})
        {
            {
                const auto first=Mark();
                const Vec base{end*(red?12.7:15.9),red?-7.:8.9,0.};
                const Color tone=red?0x7a4332:0x99704e;
                Mass(base+Up*.998,{.688,2.15,1.996},tone);
                Random spalls{uint32_t((red?3469:7937)+(end>0.?23:71))};
                for(double side:{-1.,1.})for(int j=0;j<12;++j)
                {
                    const double z=.088+j*.161;
                    const auto col=Mix(tone,Brick,spalls.Unit()*.69);
                    main.Box(base+Vec{side*.344,spalls.Range(-.831,.831),z},
                        {.024,.38,.135},Tint(col,spalls.Range(.72,1.12)));
                    if(j%3!=0)main.Box(base+Vec{side*.154,side*1.069,z},
                        {.311,spalls.Range(.085,.244),.149},Tint(col,.85));
                }
                for(int j=0;j<6;++j)if(j!=2 && j!=4)
                    main.Block(base+Vec{.03*end,-.89+.353*j,2.04},
                        {.63,.335,spalls.Range(.118,.212)},.027,0x6f655a);
                Rubble(base+East*1.07,.894,.45,18);
                Loose(first);
            }
        }
    }
}
}
