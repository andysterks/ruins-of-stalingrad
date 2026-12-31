#include "Art/Fracture.h"

namespace Volga::Breakage
{
Fabric Wreck(Tram::Mask tram,std::span<const Crater> holes)
{
    Fabric wreck;
    if(!tram)return wreck;
    auto& m=wreck.main;
    const auto d=Direction(Tram::Angle),r=d.Right();
    const auto missing=[&](int n,Tram::Panel panel){return Tram::Gone(tram,Tram::Part(n,panel));};
    // A bent skirt becomes a path up into the saloon. Its actual inclined
    // surface stops bullets. Fill the underside for feet on the same slope.
    const auto plate=[&](Vec a,Vec b,double wide,Color color,Random& rng)
    {
        // A new pit can take the ground out from under a ramp. In that
        // case leave a bent strip hanging from the sill, clear of the hole.
        const double riseAtEnd=Grade(b,holes);
        if(riseAtEnd<-.28 || Grade((a+b)*.5,holes)<-.23)
        {
            m.Beam(a,a+Unit((b-a).Flat())*.24-Up*.789,wide*.81,.072,color);
            return;
        }
        b.z+=riseAtEnd;
        const auto side=Unit((b-a).Right());
        wreck.solid.Beam(a,b,wide,.086,FillToGrade);
        const auto rise=Unit(Cross(b-a,side));
        const auto along=Unit(b-a);
        // Crumpled ribs, broad folds and a torn edge. Keep a continuous
        // solid surface across the bends, with no loose lips to catch feet.
        const Vec bend=a+(b-a)*rng.Range(.39,.65);
        Vec old[3]{};
        for(int strip=0;strip<=11;++strip)
        {
            const double k=strip/11.-.5;
            const double torn=rng.Range(-.19,.18);
            const double fold=rng.Range(-.031,.054);
            Vec cross[3]={a+side*(k*wide*.82)+rise*.043,
                bend+side*(k*wide)+rise*(.067+fold)+along*rng.Range(-.07,.09),
                b+side*(k*wide*.93)+rise*(.057+std::max(0.,torn)*.33)+along*torn};
            if(strip)
            {
                for(int j=0;j<2;++j)
                {
                    const auto enamel=Tint(color,rng.Range(.64,1.09));
                    const auto oxide=Mix(enamel,0x211d1b,j?rng.Range(.05,.59):rng.Range(.39,.94));
                    m.Quad(old[j],old[j+1],cross[j+1],cross[j],oxide);
                    m.Quad(cross[j],cross[j+1],old[j+1],old[j],Tar);
                }
                m.Beam(old[2],cross[2],.041,.047,strip%3?Tar:Metal);
            }
            if(strip==1 || strip==9 || strip==5)
            {
                m.Beam(cross[0],cross[1],.043,.037,0x292627);
                m.Beam(cross[1],cross[2],.043,.044,0x423737);
            }
            if(strip%3==0)
            {
                const Vec tip=cross[2]+along*.16+side*rng.Range(-.23,.19)+Up*rng.Range(-.06,.23);
                m.Beam(cross[2],tip,.072,.037,strip?Iron:Metal);
            }
            for(int j=0;j<3;++j)old[j]=cross[j];
        }
    };
    for(int n=0;n<Tram::Bays;++n)
    {
        const double x=Tram::Mid(n),width=Tram::Length(n);
        const bool cab=Tram::Cab(n),bed=missing(n,Tram::Bed);
        const bool top=missing(n,Tram::Lid);
        // A second hit in another compartment never reshuffles the scrap.
        Random rng{0x3acd1371u*(n+17u)};
        const auto litter=[&](Vec centre,double spread,int count){
            for(int i=0;i<count;++i)
            {
                const double angle=rng.Range(-Pi,Pi);
                auto a=centre+Direction(angle)*rng.Range(.04,spread);
                a.z=.021+Grade(a,holes);
                const auto col=i%4==0?0x793429u:i%3?0x393738u:0x66564au;
                m.Block(a+Up*.031,{rng.Range(.083,.434),rng.Range(.045,.269),rng.Range(.02,.097)},.015,col,angle);
            }
        };
        // The remnants belong to the surviving neighbour. When it too is
        // gone, nothing remains hanging over the cut.
        for(int sign:{-1,1})
        {
            const int other=n+sign;
            if(other<0 || other>=Tram::Bays)continue;
            const double edge=x+sign*width*.5;
            if(top && !missing(other,Tram::Lid))
            {
                for(int j=0;j<13;++j)
                {
                    const Vec root=Tram::At(edge+sign*.081,(j-6)*.187,3.28);
                    const Vec broken=root-d*(sign*rng.Range(.17,.68))-Up*rng.Range(.036,.42);
                    m.Beam(root,broken,rng.Range(.086,.203),rng.Range(.064,.159),j%4?0x372d26:Iron);
                    if(j%4==0)m.Beam(broken,broken-Up*rng.Range(.14,.38)+r*.106,.042,.046,0x252124);
                }
            }
            if(Tram::Cab(other))continue;
            for(int k:{-1,1})
            {
                const auto side=k<0?Tram::Left:Tram::Right;
                if(!missing(n,side) || missing(other,side))continue;
                const Vec edgeBase=Tram::At(edge,k*(Tram::Width+.077),.898);
                // A continuous torn seam, with snapped enamel over the
                // burnt edge. Vary both the crease height and the tear.
                Random fold{0x62b787fbu*uint32_t(29+3*n+sign+7*k)};
                Vec seam=edgeBase,lip=edgeBase-d*(sign*.071);
                Vec charred=edgeBase+d*(sign*.21);
                double h=0.;
                while(h<.979)
                {
                    h=std::min(.988,h+fold.Range(.051,.214));
                    const Vec next=edgeBase+Up*h;
                    const Vec curled=next-d*(sign*fold.Range(.026,.31))+r*(k*fold.Range(-.07,.227));
                    const Vec soot=next+d*(sign*fold.Range(.062,.37));
                    const Color paint=Mix(0x312423,0x814135,fold.Unit()*.81);
                    m.Quad(seam,lip,curled,next,paint);
                    m.Quad(next,curled,lip,seam,0x3b322b);
                    m.Quad(seam,next,soot,charred,0x482621);
                    m.Quad(charred,soot,next,seam,0x482621);
                    if(fold.Unit()>.63)m.Beam(lip,curled,.026,.029,0x5e5952);
                    seam=next;lip=curled;charred=soot;
                }
                const Vec bar=edgeBase+Up*.986;
                m.Beam(bar,bar-d*(sign*.285)+r*(k*.26)-Up*.15,.093,.085,0x776653);
                m.Beam(bar,bar-d*(sign*.188)+r*(k*.37)+Up*.431,.048,.067,Iron);
            }
        }
        if(bed)
        {
            // Compressed frame, clipped floor boards and a low exposed axle.
            m.Block(Tram::At(x,0.,.077),{width-.087,1.94,.152},.227,0x2b2929,Tram::Angle);
            wreck.solid.Box(Tram::At(x,0.,.083),{width-.092,1.94,.162},FillToGrade,Tram::Angle);
            for(int j=0;j<8;++j)
            {
                const double y=rng.Range(-1.1,1.1);
                m.Beam(Tram::At(x-width*.46,y,.129),Tram::At(x+width*.41,y+rng.Range(-.26,.26),rng.Range(.083,.22)),
                    rng.Range(.068,.189),.077,j%3?0x453934:0x672e26);
            }
            for(int sign:{-1,1})
            {
                const int other=n+sign;
                if(other>=0 && other<Tram::Bays && !missing(other,Tram::Bed))
                {
                    const double edge=x+sign*width*.5;
                    plate(Tram::At(edge+sign*.033,0.,.835),Tram::At(edge-sign*.846,0.,.09),1.34,0x4e4942,rng);
                }
                if(n==1 || n==3)
                {
                    const Vec hub=Tram::At(x+sign*.57,sign*1.222,.101);
                    const auto axle=Unit(Vec{.02,sign*.2,1.});
                    m.Tube(hub-axle*.093,hub+axle*.091,.376,Iron,12);
                    m.Tube(hub+axle*.094,hub+axle*.141,.182,Tar,10);
                }
            }
            litter(Tram::At(x,0.,.016),2.02,26);
            // Delaminated flooring and folded running boards at the rail.
            for(double k:{-1.,1.})
            {
                const Vec tie=Tram::At(x,k*.98,.149);
                for(int j=-2;j<=2;++j)
                {
                    const auto a=tie+d*(width*.17*j);
                    const auto tip=a+r*(k*rng.Range(.21,.59))+d*rng.Range(-.18,.18)-Up*.072;
                    m.Beam(a,tip,width*.149,.071,j%2?0x4b3d33:0x2c2825);
                }
            }
        }
        else
        {
            // Where a central hit split the frame, the remaining ends
            // expose their blackened ribs and bent floor runners.
            for(int sign:{-1,1})
            {
                const int other=n+sign;
                if(other<0 || other>=Tram::Bays || !missing(other,Tram::Bed))continue;
                const auto edge=Tram::At(x+sign*width*.5,0.,.38);
                for(double y:{-1.,-.85,.85,1.})
                    m.Beam(edge+r*y,edge+r*y+d*(sign*rng.Range(.24,.65))-Up*.28,.13,.15,0x242428);
            }
            if(cab && Tram::Gone(tram,Tram::Nose(n)))
            {
                const double side=n?1.:-1.;
                plate(Tram::At(side*5.17,0.,.837),Tram::At(side*6.67,0.,.057),1.71,0x79372b,rng);
            }
        }
        for(int sign:{-1,1})
        {
            const auto side=sign<0?Tram::Left:Tram::Right;
            if(!bed && missing(n,side))
            {
                const double outer=sign*(top?rng.Range(2.43,2.71):rng.Range(2.61,2.86));
                const double twist=top?(n%3?-.221:.26):.038;
                const auto enamel=cab?0x453f38u:top?(n%3?0x553b31u:0x412f26u):0x85382du;
                plate(Tram::At(x,sign*1.169,.837),Tram::At(x+twist,outer,.057),width*(top?.68:.83),enamel,rng);
                litter(Tram::At(x,outer,.019),1.08,top?14:9);
                if(top && !cab)
                {
                    const double direction=n%3?-1.:1.;
                    const Vec end=Tram::At(x-direction*.92,sign*1.21,.83);
                    m.Beam(end,end-d*(direction*.16)+r*(sign*.54)-Up*.41,.26,.095,0x3d2c27);
                    m.Beam(end,end+r*(sign*.62)+Up*.44,.079,.069,0x684238);
                    m.Beam(end+r*(sign*.62)+Up*.44,end+r*(sign*1.11)-Up*.18+d*.13,.064,.052,0x342c26);
                }
                if(!cab)for(int end:{-1,1})
                {
                    const Vec edge=Tram::At(x+end*width*.449,sign*1.18,.835);
                    m.Beam(edge,edge+d*(end*.123)+r*(sign*.365)+Up*rng.Range(.05,.47),.088,.09,0x462c29);
                }
            }
            if(!top)continue;
            if(!bed && !cab && !missing(n,side))
            {
                const Vec post=Tram::At(x,sign*Tram::Width,2.79);
                m.Beam(post,post+r*(sign*.362)+Up*.32,.117,.127,0x4a3934);
                m.Beam(post+r*(sign*.362)+Up*.32,post+r*(sign*.68)+d*.54+Up*.197,.072,.067,Iron);
            }
            // Thrown sheets and window bars broken beyond the track.
            auto foot=Tram::At(x+rng.Range(-.32,.32),sign*rng.Range(2.91,3.39),.031);
            foot.z+=Grade(foot,holes);
            const auto across=Direction(Tram::Angle+rng.Range(-.52,.49));
            auto high=foot+across*std::min(1.02,width*.49);
            high.z=Grade(high,holes)+rng.Range(.16,.238);
            m.Beam(foot-across*.35,high,.63,.059,0x393938);
            m.Beam(high,high+across*.374-Up*.175,.619,.048,0x5b524a);
            m.Beam(foot-across*.55+Up*.084,high+r*.165,.063,.075,0x3c2f2c);
            litter(foot,.83,7);
        }
    }
    return wreck;
}
}
