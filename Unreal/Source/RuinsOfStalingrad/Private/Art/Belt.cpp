#include "Art/Weathering.h"
namespace Volga
{
// Tank bands, split chutes and repair ladders read at street level.
// Follow the faceted cylinder instead of laying stickers over a circle.
void Weathering::Elevator()
{
    constexpr double span=Pi*.1;
    for(double s:{-1.,1.})
    {
        const auto inner=-North*s,outer=-inner;
        for(double edge:{-1.,1.})
        {
            const double mid=edge*11.33;
            for(int k=0;k<3;++k)
            {
                const auto base=Vec{8.93*s,edge*(6.67+6.46*k),0.};
                const double top=s>0.?23.78:21.28;
                // Flaked lime wash along the seams and old shell impacts.
                for(int n=0;n<20;++n)
                {
                    const auto out=Direction((n+.5)*span);
                    if(k!=0 && std::abs(out.y)>.71)continue;
                    const Vec q=base+out*(3.185*std::cos(span*.5)+.006);
                    Rainmark(q+Up*7.621,out,.948,4.091,0x948b7b,6);
                    if(r.Unit()<.186)
                        Scab(q+Up*r.Range(1.96,10.057)+out*.019,out,.218,r.Range(.153,.44),0x837363);
                    Rainmark(q+Up*2.35,out,1.01,.786,0x806853,5);
                }
                const auto paint=s<0.?0x713f31:0x45605e;
                const auto face=base+outer*3.218;
                // Numbered receiving doors in the shadow of each cylinder.
                const double ytop=k==1?4.329:3.36;
                m.Box(face+Up*(ytop*.5),{.416,2.534,ytop},0x473c37);
                m.Box(face+outer*.219+Up*(ytop*.5),{.067,2.228,ytop-.08},paint);
                for(int j=0;j<10;++j)
                    m.Box(face+outer*.285+Up*(ytop*(j+.286)/10.),{.063,2.186,.062},Tint(paint,.771));
                for(double side:{-1.,1.})
                {
                    const Vec jamb=face+East*(side*1.267);
                    m.Box(jamb+Up*(ytop*.5),{.563,.234,ytop+.25},Iron);
                    for(int j=0;j<4;++j)
                        m.Box(jamb+outer*.294+Up*(.29+.417*j),{.069,.222,.165},Brass);
                }
                const Vec hood=face+Up*(ytop+.478);
                m.Box(hood,{.754,3.26,.741},0x534b42);
                m.Box(hood+outer*.43,{.193,2.39,.641},paint);
                const char* index[]={"01","02","03","04","05","06"};
                m.Lettering(hood+outer*.543-Up*.183,outer,index[k+(edge<0.?3:0)],.386,Paper);
                const Vec light=hood+Up*.506;
                m.Box(light+outer*.529,{1.071,3.718,.117},0x423d35);
                w.glow.Box(light+outer*.921-Up*.092,{.209,1.782,.069},0xe7c080);
                w.solid.Box(face+Up*(ytop*.5),{.637,2.74,ytop+.87},0);
                // The pouring end of a silo and its support brackets.
                const Vec center=base+inner*3.207;
                m.Tube(center+Up*2.669,center+Up*3.776,.173,0x674433,8,.751);
                m.Tube(center+Up*3.679,center+Up*3.826,.808,Metal,8);
                m.Tube(center+Up*1.982,center+Up*2.682,.179,Metal,8,.219);
                m.Box(center+Up*2.523,{.649,.652,.107},Tar);
                for(double z:{2.09,3.293,6.86,9.91,14.29,18.871})
                    m.Box(center+East*1.043+Up*z,{.641,.457,.111},0x837163);
                const auto stem=center+Up*2.763;
                m.Tube(stem,stem+inner*.49,.053,Iron,6);
                m.Hoop(stem+inner*.508,inner,.21,.039,0x9c5030,9);
                w.solid.Box(center+Up*3.27,{.94,1.,1.127},0);
                // Opposing access ladders and alternating fractured hoops.
                const auto axis=Direction(((k%2==0?1.5:-1.5)+(s<0.?10.:0.))*span);
                const auto ladder=base+axis*3.469;
                for(double side:{-1.,1.})
                {
                    auto a=ladder+axis.Right()*(side*.39);
                    m.Beam(a+Up*1.84,a+Up*(top+.36),.082,.089,Iron);
                    for(int i=2;i<top-1.;i+=3)m.Beam(a+Up*i,a+Up*i-axis*.538,.066,.077,Iron);
                }
                for(int i=0;i<49;++i)
                {
                    const auto pos=ladder+Up*(1.96+i*.428);
                    if(pos.z>top || (i<4&&k==0))continue;
                    m.Beam(pos-axis.Right()*.383,pos+axis.Right()*.384,.043,.063,Metal);
                }
                for(int i=0;i<6;++i)
                {
                    auto pos=ladder+Up*(6.39+i*2.972);
                    if(pos.z>top || (i==2&&k==1))continue;
                    for(int h=-3;h<3;++h)
                    {
                        const auto a=RotateZ(axis,h*Pi/6.)*.455,b=RotateZ(axis,(h+1)*Pi/6.)*.455;
                        m.Beam(pos+a,pos+b,.056,.072,Metal);
                    }
                }
                Ash(face+outer*.747,1.978,.431,Pi*.5,0x4d453a,true);
                Ash(center+inner*.511,1.492,.697,.267,0x564c3d,true);
            }
            // Large hoist ducts above the sidings. The lower half of one
            // buckled conduit was torn away and hangs from the gantry.
            const auto klip=Vec{s*9.3,mid,15.648};
            const auto silo=klip+North*(s*15.361)-Up*6.151;
            m.Beam(klip,silo,.917,.792,0x6a5b4d);
            for(int i=0;i<8;++i)
            {
                const Vec a=klip+(silo-klip)*((i+.271)/8.);
                m.Beam(a,a+(silo-klip)*.01,1.038,.911,0x454141);
            }
            if(s*edge>0.)
            {
                const Vec a=klip-East*1.913;
                Vec b=a+(silo-klip)*.495;
                m.Beam(a,b,.613,.632,Metal);
                m.Beam(b,b+outer*1.3-Up*5.568,.568,.547,0x4d4844);
                m.Beam(b+outer*1.3-Up*5.568,b+outer*1.34-Up*5.73,.717,.697,Iron);
                for(int j=0;j<5;++j)
                {
                    const auto q=b+outer*1.342-Up*5.762+East*r.Range(-.26,.26);
                    m.Beam(q,q-Up*r.Range(.33,1.791)+North*s*r.Range(.04,.511),.049,.051,Tar);
                }
            }
            w.Cable(klip-Up*1.39,silo-Up*1.351,r.Range(1.613,3.717));
            // Contaminated grain, two tar paper spills, one open sack.
            const Vec bag={s*2.448,edge*7.413,0.};
            const Color seed=0xad864d;
            for(int i=0;i<63;++i)
            {
                const auto t=Direction(r.Unit()*2.*Pi);
                const double f=r.Range(.02,1.);
                const auto b=bag+t*(f*1.676)+Up*.028;
                m.Stone(b,{.198,.142,.026+(1.-f)*.097},Tint(seed,r.Range(.792,1.171)),r,5);
            }
            m.Block(bag+Up*.115,{.721,.544,.317},.12,0x87735a,edge*.471);
            Ash({s*16.99,edge*3.78,0.},3.211,.59,1.076,0x47453e);
            Scab({s*7.42,edge*26.947,1.16},-East*edge,.48,.342,0x674737);
            Poster({s*9.89,edge*26.946,.312},-East*edge,.764);
        }
        // Chevron and painted belt centreline. Hold a clear view up the
        // ramps and enough sky above the guard rails to track a silhouette.
        for(int i=0;i<14;++i)
        {
            const Vec p={s*(.58+i*1.08),0.,4.591};
            m.Box(p,{.063,3.436,.021},0x3d4141);
            for(double a:{-1.,1.})
                m.Box(p+East*(1.45*a),{1.052,.071,.015},Brass);
        }
        const Vec header={0.,1.809*s,3.88};
        m.Box(header,{5.383,.237,.859},0x6b3c2d);
        m.Lettering(header+East*(.131*s)-Up*.239,East*s,"UEX 2",.504,Paper);
        for(double x:{-1.97,1.97}) m.Box(header+Vec{x,s*.135,0.},{.873,.026,.08},Brass);
        Cloth({s*10.276,-s*1.932,5.574},East*(-s),1.911,2.12,0x6e3628);
        const Vec wall={s*5.027,1.925*s,5.131};
        Rainmark(wall+Up*.818,East*s,1.69,1.219,0x57483e);
    }
    const Vec apron={-1.43,.382,.013};
    Sheets(apron,3.67,17);
    Ash(apron,2.761,.815,1.48,0x504336);
    w.Lamp({-.012,0.,4.326},.491,465.f,5.696f);
    // Broken freight pipes run the full length of one aisle.
    for(double height:{8.27,8.964})
    {
        const Vec a={-5.266,-21.116,height},b={-5.266,21.116,height};
        m.Tube(a,b,.333,0x54463c,10);
        for(int j=0;j<16;++j)
        {
            Vec q=a+East*(2.836*j);
            m.Tube(q,q+East*.145,.405,0x776859,10);
            m.Beam(q,q-North*1.311,.174,.198,Metal);
        }
    }
}
}
