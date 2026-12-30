#include "Art/Weathering.h"

namespace Volga
{
void Weathering::Apartments()
{
    for(double s:{-1.,1.})
    {
        w.flats[s>0.].dressing[0]=w.Mark();
        const Vec f=-East*s;
        const auto at=[&](double x,double y,double z=0.){return Vec{x*s,y*s,z};};
        const auto paint=s>0.?0xad875d:0x914c3b;
        const auto pane=s>0.?0x614238:0x373f3e;
        // Bolt holes, cold streaks, fallen render and banded chimney pots.
        for(int k=-4;k<=4;++k)
        {
            const double x=4.16*k;
            for(int j=0;j<3;++j)
            {
                if((k==-3&&j>0)||(k==2&&j==2))continue;
                const double offset=3.32*j;
                const Vec p=at(x+1.371,12.191,offset);
                Rainmark(p+Up*3.084,f,.957,2.73,Tint(paint,.848),6);
                if(r.Unit()<(j==1?.46:.27))
                {
                    const Vec hit=p+Up*r.Range(1.23,2.71);
                    Scab(hit,f,.296,.251,Tint(paint,.573));
                    for(int i=0;i<6;++i)
                    {
                        const auto chip=hit+at(r.Range(-.301,.369),-.021,r.Range(-.53,.47));
                        m.Tube(chip,chip+f*.019,.032,0x42362e,6,.043);
                    }
                }
                if(k==0&&j==0)continue;
                auto c=Mix(Burnt,0x303231,.42);
                for(int i=0;i<4;++i)
                    m.Box(at(x-1.66+(i%2)*.153,12.197,offset+.195+i*.159),{.329,.053,.141},Tint(c,r.Range(.781,1.124)));
            }
            if(k%2==0&&k!=2)
            {
                const double h=r.Range(1.31,4.46);
                Vec stack=at(x+1.41,16.01,8.89);
                m.Box(stack+Up*h*.5,{.881,.931,h+4.62},0x563731);
                stack=stack+Up*(h+2.314);
                m.Box(stack,{1.059,1.113,.296},0x856657);
                for(int i:{-1,1})m.Tube(stack+North*(.236*i),stack+North*(.236*i)+Up*.681,.185,Tar,8,.168);
            }
        }
        // Scorched floor joists and a length of roof torn free of the
        // gable. Keep the breached upper window physically open.
        for(int i=0;i<7;++i)
        {
            const Vec joist=at(-17.263+i*.815,15.12,6.847);
            const Vec tip=joist+at(.353,-r.Range(2.,6.383),r.Range(-.445,1.179));
            m.Beam(joist,tip,.198,.164,0x433631);
            if(i%3==0)m.Beam(tip,tip+at(1.67,-.14,-1.86),.12,.106,Tar);
        }
        const Vec spar=at(4.33,12.11,10.92);
        const Vec other=at(11.282,9.332,7.482);
        m.Beam(spar,other,.298,.379,pane);
        m.Beam(other,at(13.7,12.28,7.738),.216,.251,Tar);
        m.Beam(at(-16.25,12.105,10.52),at(-16.446,13.91,7.397),.183,.18,Tar);
        w.Cable(at(-16.25,12.105,10.52),at(7.317,10.8,9.193),2.981);
        Cloth(at(-4.059,10.69,4.288),f,1.14,1.13,s>0.?0x994330:0x5b6866);
        Cloth(at(12.467,12.044,9.192),f,1.26,2.16,0x8b473c);
        for(double dz:{0.,3.32})
        {
            // Each room has a differently worn section of parquet. The
            // cross-corridor stays clear for a running or prone player.
            for(int i=0;i<36;++i)
            {
                auto c=Mix(0x675044,0x8b6e51,r.Unit());
                const double x=-17.75+i*1.01;
                m.Box(at(x,17.825,dz+.003),{.992,2.576,.0093},c);
                if(i%2==0)
                {
                    m.Box(at(x+.218,17.841,dz+.008),{.037,2.571,.006},Tint(c,.736));
                    m.Box(at(x-.289,17.839,dz+.008),{.026,2.574,.006},Tint(c,.712));
                }
            }
            for(double x:{-12.45,-4.15,4.15,12.45})
            {
                for(double y:{14.61,20.956})
                {
                    const auto edge=at(y<17.?w.PartitionX(x,dz):x,y,dz);
                    const auto wall=dz>1.?0x66584a:0x514943;
                    for(double sign:{-1.,1.})
                    {
                        const Vec face=North*(s*sign);
                        const auto fillet=edge+face*.166;
                        m.Box(fillet+Up*.077,{.087,3.753,.156},wall);
                        m.Box(fillet+Up*1.285,{.106,3.758,.058},Wood);
                        m.Box(fillet+Up*2.998,{.144,3.676,.188},0x9e917d);
                        for(int j=0;j<6;++j)
                        {
                            auto a=fillet+East*(j*.56-1.541);
                            m.Box(a+Up*.632,{.085,.047,1.209},Tint(wall,1.19));
                        }
                        if(y>17.)
                            Rainmark(edge+face*.143+Up*2.846,face,3.31,1.12,0x676f67,12);
                        else
                        {
                            m.Box(edge+face*.186+Up*2.126,{.091,.945,.751},wall);
                            m.Box(edge+face*.241+Up*2.126,{.052,.849,.671},0xb19773);
                            m.Box(edge+face*.279+Up*2.126,{.031,.686,.516},0x414546);
                        }
                    }
                }
                if(x<0.)Poster(at(x+.146,21.72,1.316+dz),North*s,.76,x< -6.?1:0);
                const Vec end=at(x,16.584,dz);
                m.Box(end+Up*1.513,{.368,.113,3.076},Tint(0x6c6455,r.Range(.7,1.1)));
                m.Box(end+Up*1.71,{.319,.144,.32},pane);
                m.Lettering(end-f*.084+Up*1.61,-f,x<0.?(dz?"04":"01"):(dz?"05":"02"),.191,Paper);
                Ash(at(x+.489,19.339,dz+.027),.711,.492,.27,0x554b42,true);
            }
            for(double sign:{-1.,1.})
            {
                const auto b=at(16.87*sign,20.937,dz);
                // Salvaged iron bed frame, sagging pinstriped mattress.
                w.Mass(b+Up*.247,{2.108,.891,.494},0x5c5550);
                m.Block(b+Up*.522,{2.21,.911,.157},.056,0x99886e);
                for(int k=-6;k<=6;++k)m.Box(b+North*(k*.14)+Up*.604,{.022,.841,.009},0x695f51);
                m.Box(b+North*(.727*sign)+Up*.693,{.467,.761,.168},0xb09c7e);
                m.Box(b-North*(.621*sign)+Up*.636,{.82,.941,.119},0x534e3e);
                for(double a:{-1.,1.})
                {
                    auto end=b+North*(a*1.082);
                    for(double side:{-1.,1.})
                        m.Tube(end+East*(side*.44),end+East*(side*.44)+Up*.924,.038,pane,6);
                    m.Tube(end-East*.446+Up*.9,end+East*.446+Up*.9,.042,pane,6);
                }
                const Vec q=at(sign*3.58,13.72,dz);
                w.Mass(q+Up*.513,{.659,.631,1.027},0x49433d);
                m.Tube(q+Up*.941,q+Up*3.18,.097,Tar,8);
                for(double z:{1.464,2.61})m.Tube(q+Up*z,q+Up*(z+.074),.117,Metal,8);
                m.Box(q-f*.354+Up*.584,{.506,.093,.478},Iron);
                m.Box(q-f*.41+Up*.584,{.381,.074,.35},0x2a2a26);
                Ash(q-f*.696,.933,.865,.134,0x48413b,true);
                Sheets(at(12.741*sign,18.142,dz+.007),2.13,11,.78);
                Sheets(at(8.869*sign,14.432,dz+.047),1.58,5,.964);
            }
            const Vec pole=at(-2.552,17.919,dz+2.911);
            for(double sign:{-1.,1.})
            {
                const Vec p=pole+North*(sign*8.7);
                m.Beam(p-North*6.66,p+North*6.66,.081,.091,Iron);
            }
            w.Lamp(at(0.,17.841,dz+3.029),.237,124.f,4.419f);
        }
        w.litter[s>0.][0]=w.flats[s>0.].dressing[1]=w.Mark();
        for(int i=0;i<5;++i)
        {
            Ash(at(i*7.4-14.8,11.3),2.871,.441,.059,0x514741);
            Sheets(at(i*6.2-12.46,r.Range(5.7,11.46)),2.13,6,.844);
        }
        for(double k:{-1.,1.})
        {
            Vec b=at(k*13.41,7.48,.013);
            for(int j=0;j<37;++j)
            {
                const auto p=b+Direction(2.*Pi*r.Unit())*r.Range(.679,2.663);
                const Vec e=Direction(2.*Pi*r.Unit())*.128;
                m.Quad(p-e,p-e.Right()*.56,p+e+Up*.026,p+e.Right()*.62,Mix(0x593e27,0x9b6a37,r.Unit()));
            }
        }
        w.litter[s>0.][1]=w.Mark();
    }
    w.litter[2][0]=w.Mark();
    Ash({.37,2.467,0},3.88,.816,.071,0x48423c);
    Sheets({-2.,1.48,0},3.722,16);
    w.litter[2][1]=w.Mark();
}
}
