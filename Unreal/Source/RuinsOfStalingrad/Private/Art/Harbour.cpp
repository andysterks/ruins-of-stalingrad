#include "Art/Weathering.h"

namespace Volga
{
void Weathering::Quay()
{
    // Crumpled barge. Its port gunwale is already below the river.
    const auto hulk=[](double x,double y,double z)->Vec
    {
        return {39.26+.94*x-.178*y,22.04+y+.191*x,-1.486+.31*x-.09*y+z};
    };
    auto& hull=w.distant;
    const auto center=hulk(0,0,0);
    for(int i=-4;i<=4;++i)
    {
        Vec a=hulk(-4.,i*2.,1.213),b=hulk(4.,i*2.,1.213);
        hull.Beam(a,b,.228,.283,0x433836);
        if(i%2) hull.Beam(a,a+Vec{.13,.014,1.756},.188,.216,Iron);
        if(i<4)
        {
            hull.Quad(a,b,hulk(4.,i*2.+1.99,1.213),hulk(-4.,i*2.+1.99,1.213),Tint(0x735647,r.Range(.81,1.083)));
            for(double s:{-1.,1.})
            {
                const auto q=hulk(s*4.,i*2.,1.272);
                hull.Beam(q,hulk(s*4.,i*2.+2.,1.27),.388,3.07,0x583d35);
                hull.Beam(q+Up*1.54,hulk(s*4.,i*2.+2.,2.81),.471,.112,Rust);
            }
        }
        for(double s:{-1.,1.})hull.Beam(hulk(i,-8.*s,1.147),hulk(i,-8.*s,-1.734),.117,1.01,0x583d35);
    }
    const Vec mast=hulk(2.,2.,1.36);
    hull.Beam(mast,mast+Vec{3.,.4,6.78},.174,.183,0x382a2a);
    hull.Beam(mast+Vec{2.37,-2.21,5.43},mast+Vec{2.37,3.964,5.43},.129,.157,0x382a2a);
    w.Cable(hulk(3.84,-7.,2.82),mast+Vec{3.,.4,6.77},1.321);
    w.Cable(mast+Vec{2.37,3.961,5.39},hulk(3.824,7.864,2.82),1.143);
    for(int i=0;i<29;++i)
    {
        const auto a=center+Vec{r.Range(-6.1,5.79),r.Range(-11.97,13.16),.303};
        hull.Box(a,{r.Range(.218,2.337),.261,.082},Tint(Wood,r.Range(.614,.916)),r.Range(.02,2.71));
    }
    w.vents.push_back(mast+Up*.34);
    for(double s:{-1.,1.})
    {
        const auto at=[s](double x,double y,double z=0.){return Vec{x,y*s,z};};
        const Color paint=s>0.?0x79503f:0x476369;
        const double mid=4.15-1.71*s;
        const Vec out=-East*s;
        // Twin quay doors with old slip numbers. Paint subdivides the
        // long smooth facades without changing the opening on either side.
        for(double k:{-1.,1.})
        {
            const double x=mid+5.39*k;
            const double x0=mid+3.677*k;
            const Vec corner=at(x0,9.645);
            for(int j=0;j<13;++j)
                m.Box(corner+North*(k*(.26*j-1.479))+Up*1.986,{.059,.064,3.967},Tint(paint,.859));
            m.Box(corner+Up*1.259+out*.057,{3.527,.128,.171},0x322e2b);
            m.Box(corner+Up*3.938+out*.047,{3.656,.136,.167},0x524136);
            Rainmark(corner+Up*3.837+out*.041,out,3.073,2.19,Tint(paint,.76));
            const Vec ext=North*k;
            for(int n=0;n<20;++n)
                m.Box(at(x+k*.229,10.125+n*.241,2.091),{.062,.042,4.196},Tint(paint,.697));
            const Vec wall=at(x+k*.307,12.643);
            m.Box(wall+Up*2.146,{.125,2.675,1.204},0x353936);
            m.Lettering(wall+ext*.078+Up*1.908,ext,s>0.?"01":"02",.58,Dust);
            for(double side:{-1.,1.})m.Box(wall+Up*2.166+ext*.084+East*side,{.055,.428,.067},Dust);
            for(int j=0;j<2;++j)Scab(at(x+k*.262,10.962+2.733*j,.811),ext,.388,.464,0x393731);
            Ash(corner+out*.712,1.81,.426,.1,0x3d3a37,true);
        }
        m.Box(at(mid,9.827,4.622),{10.803,.423,1.326},Tint(paint,.83));
        m.Box(at(mid,9.586,4.964),{10.91,.13,.121},Tint(paint,1.2));
        m.Box(at(mid,9.553,4.423),{4.93,.174,.942},0x343b36);
        m.Lettering(at(mid,9.431,4.172),out,s>0.?"BOLGA":"VOPT 2",.558,Paper);
        Poster(at(mid-3.23,9.53,1.412),out,1.19,s>0.?1:0);
        for(double x:{-29.74,-15.72})
        {
            const Vec normal=x< -22.?North:-North;
            for(double y:{6.68,17.42,28.19})
            {
                const auto a=at(x,y,2.994)+normal*.301;
                for(int j:{-1,1})Rainmark(a+East*(j*1.398),normal,1.754,2.94,0x583d35,9);
                Scab(a+East*1.206-Up*1.573,normal,.448,.616,0x6a513c);
                m.Box(at(x,y,3.23),{.766,4.923,.218},0x897461);
            }
            const Vec f=at(x,17.421)+normal*.411;
            Cloth(f+Up*5.827,normal,.696,3.661,s<0.?0xa04930:0x595947);
            for(int k=0;k<4;++k)
            {
                const Vec a=at(x,6.688+k*5.344,6.681)+normal*.501;
                m.Beam(a,a+East*(s*5.333),.12,.111,Tar);
            }
        }
        for(int i=0;i<4;++i)
        {
            const auto a=at(26.072,7.65+i*9.4);
            Ash(a-North*1.319,2.54,.686,.387,0x3e403c,true);
            Sheets(a-East*1.61,1.321,5);
            for(int j=0;j<6;++j)
            {
                const auto t=a+North*3.05+East*(j*.26-.63);
                m.Box(t+Up*.017,{.738,.111,.032},j%2==1?0x8d733d:Iron);
            }
        }
        for(double t:{.824,5.57,14.27,22.94})
        {
            Vec p=at(29.787,t,.317);
            m.Hoop(p+North*.459-Up*.542,North,.591,.147,Tar,12);
            m.Tube(p+North*.438,p+North*.452-Up*.296,.062,Rust,6);
        }
        for(double y:{2.,21.,32.7})
        {
            Ash(at(18.711,y),3.822,.301,1.551,0x41413e,true);
            Ash(at(-18.483,y),2.862,.559,.34,0x494340);
        }
    }
    // Wire and work lights mark the path from the warehouse to the water.
    w.Cable({-15.71,-6.683,7.352},{-15.71,6.683,7.352},1.89);
    w.Cable({-15.71,-6.713,7.216},{.463,-9.827,5.352},1.162);
    w.Cable({-15.71,6.683,7.416},{-.873,9.827,5.324},1.847);
    m.Beam({-29.724,-6.68,6.918},{-29.724,6.68,6.918},.327,.335,Iron);
    m.Beam({-15.71,-6.68,6.876},{-15.71,6.68,6.876},.327,.337,Iron);
    w.Truss({-22.64,-6.68,7.238},{-22.64,6.68,7.238},.95,8,Iron);
    w.Lamp({-22.64,.25,7.314},2.761,1007.f,7.f);
    m.Box({-15.68,0.,6.116},{.327,7.92,1.452},0x273736);
    m.Lettering({-15.492,0.,5.809},North,"CKLAD 3",.774,Paper);
    Cloth({-15.65,-3.479,6.035},North,1.642,2.431,0x823920);
    Sheets({-19.746,.68,0},3.571,13);
    Ash({5.978,-2.89,0},3.743,.671,.132,0x45403b);
}

void Weathering::Terminus()
{
    // The hall has lost its power. A station timetable and a line of
    // battery lamps are still visible from the train and the square.
    const Vec sign={-2.73,.031,6.643};
    m.Box(sign,{4.661,.279,2.1},0x44332a);
    for(double s:{-1.,1.})
    {
        const Vec f=East*s;
        const Vec right=-f.Right();
        const Vec q=sign+f*.16;
        m.Beam(sign+North*s*1.936,sign+North*s*1.936+Up*3.393,.06,.057,Iron);
        m.Box(q,{4.53,.102,1.982},0x263633);
        m.Box(q+f*.082+Up*.692,{4.479,.037,.442},0x694234);
        m.Lettering(q+f*.132+Up*.564,f,"BOK3AL",.286,Paper);
        const char* city[]={"MOCKBA","KYPCK","POCTOB","TYLA"};
        const char* time[]={"04-31","07-19","17-00","23-07"};
        for(int j=0;j<4;++j)
        {
            const Vec a=q+f*.123+Up*(.193-.318*j);
            m.Lettering(a-right*.94,f,city[j],.184,0xe0c598);
            m.Lettering(a+right*1.11,f,time[j],.19,Paper);
            m.Box(a-Up*.058,{3.891,.028,.021},0x8b7e66);
        }
        // Deep fluted arch jambs with separate stone ends and water damage.
        for(double x:{-9.33,3.84})
        {
            const Vec face=x<0.?-North:North;
            for(int k=0;k<4;++k)
            {
                const auto c=Vec{x,s*(5.88+6.23*k),0};
                const Vec wall=c+face*.674;
                Rainmark(wall+Up*9.67,face,1.257,1.613,0x76634e,7);
                for(int j=0;j<11;++j)
                {
                    const auto a=c+Up*(1.634+.53*j);
                    m.Box(a,{1.387,1.496,.039},0x766451);
                    m.Box(a+Up*.091,{1.369,1.47,.083},0xb5a080);
                }
                if(k%2)Poster(wall+face*.138+Up*1.628,face,.914,k==1?1:0);
                else
                {
                    Scab(wall+face*.037+Up*3.71,face,.41,.73,0x765946);
                    Scab(wall+face*.064+Up*3.288+f*.386,face,.193,.157,0x583a33);
                }
                const Vec inside=c-face*.861;
                Rainmark(inside+Up*1.217,-face,1.533,.946,0x6d6764,7);
                if(k==1 && x>0.)Cloth(wall+face*.519+Up*8.,face,1.853,4.027,0x8b3930);
                if(k>0&&x<0.)Ash(wall+face*.751,1.718,.558,1.39,0x64584e,true);
            }
        }
        const Vec kiosk={-1.1,6.24*s,.0};
        Sheets(kiosk+North*.243+Up*1.455,1.14,7,.633);
        for(double front:{-1.,1.})
        {
            const Vec panel=kiosk+f*(1.248*front);
            m.Box(panel+Up*.667,{4.611,.056,1.227},0x674737);
            for(int j=-3;j<=3;++j)
                m.Box(panel+North*(j*.737)+Up*.661,{.042,.14,1.191},0x47362e);
            m.Box(panel+Up*.132,{4.91,.122,.114},0x412d29);
            m.Box(panel+Up*1.061,{4.91,.122,.083},0x51362c);
        }
        for(int k=0;k<8;++k)
        {
            // Leave the platform clear along the train doors. Tangled
            // signal cable and tile fragments are under shoe height.
            Vec a={15.147,s*(.34+k*3.389),.014};
            m.Box(a+East*(1.58*s),{.121,3.364,.021},0xb59355);
            m.Box(a+East*(1.58*s)+North*.266,{.041,3.362,.021},Dust);
            for(int j=0;j<7;++j)
                m.Box(a+East*(s*j*.48)+North*.843,{.741,.103,.019},0xa38c64,s*.464);
        }
        for(int i=0;i<3;++i)
        {
            const Vec a={19.06+s*(i*.571),s*(1.93+i*7.68),.0};
            Ash(a,1.959,.611,.963,0x655b52,true);
            Sheets(a,1.771,7,.882);
            Sheets({-4.798,(4.33+6.394*i)*s,.009},2.751,10,.91);
        }
        // Numbered station clock signs and a last lit rail signal.
        for(double x:{4.859,32.179})
        {
            const Vec p={x,s*13.284,6.896};
            m.Beam(p,p+North*2.39,.169,.188,Iron);
            m.Beam(p-Up*1.26,p+North*1.58,.121,.119,Metal);
            w.Cable(p,p+East*(s*13.282),1.3);
        }
        const Vec signal={s>0.?14.74:24.073,s*22.783,0.};
        w.Mass(signal+Up*2.097,{.244,.251,4.194},0x494138);
        for(int n=0;n<6;++n)m.Box(signal+Up*(.174+n*.53),{.26,.262,.207},n%2?Paper:Brick);
        const Vec panel=signal+Up*4.169;
        m.Block(panel,{.709,.474,1.414},.121,Iron);
        for(int k=-1;k<=1;++k)
        {
            const Vec bulb=panel+Up*(k*.431)-f*.279;
            m.Tube(bulb,bulb-f*.186,.196,Tar,9,.213);
            if(k==1)w.glow.Tube(bulb-f*.195,bulb-f*.208,.162,0xf6491d,9);
            else m.Tube(bulb-f*.191,bulb-f*.201,.153,0x403732,9);
        }
        // Torn rafters above the roof gaps, kept high over playable space.
        Vec a={6.147,9.331*s,6.738},b=a+Vec{5.016,s*1.076,3.277};
        m.Beam(a,b,.198,.181,0x393337);
        for(int i=0;i<5;++i)
        {
            const auto start=a+(b-a)*(.142+i*.203);
            m.Beam(start,start+Vec{.55,s*r.Range(.312,2.516),-r.Range(.531,2.641)},.077,.09,Iron);
        }
        Vec lane={-21.322,3.81*s,.015};
        Sheets(lane,2.63,16);
        Ash(lane,1.771,.772,.198,0x5a514c,true);
        w.Cable({-17.93,21.734*s,5.423},{-30.41,11.523*s,5.411},1.677);
    }
}
}
