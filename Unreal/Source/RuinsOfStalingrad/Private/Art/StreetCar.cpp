#include "Art/Fracture.h"

namespace Volga
{
// Author the coach in complete, capped sections. Every roof seam is above
// a pillar. All the hardware, seats and signs go with their bearing panel.
void Works::StreetCar()
{
    using namespace Tram;
    const auto d=Direction(Angle),r=d.Right();
    auto start=Mark();
    const auto save=[&](int id){
        // The initial client arena is built from Works before Split.
        // Preserve the exact same support IDs as the reassembled street.
        main.Attach(start.main,Breakage::Amount+id);
        const auto end=Mark();
        carriage.push_back({{start,end},id});
        start=end;
    };
    constexpr Color red=0x9d4232;
    for(int n=0;n<Bays;++n)
    {
        const double x=Mid(n),l=Length(n),s=n?1.:-1.;
        Mass(At(x,0.,.669),{l,Width*2.,.44},0x463e36,Angle);
        solid.Box(At(x-(Cab(n)?s*.185:0.),0.,.257),{l-(Cab(n)?.37:0.),2.*Width-.41,.49},0,Angle);
        for(double k:{-1.,1.})
        {
            main.Box(At(x,k*Width,.765),{l,.115,.245},Iron,Angle);
            main.Box(At(x,k*.675,.34),{l-.03,.217,.295},Tar,Angle);
            if(n==1 || n==3)for(double b:{-.74,.74})
            {
                const Vec p=At((n==1?-1.:1.)*(Half-2.15)+b,k*.81,.463);
                main.Tube(p-r*.114,p+r*.114,.389,Iron,12);
                main.Tube(p+r*.115*k,p+r*.162*k,.217,Tar,10);
                main.Tube(p+r*.162*k,p+r*.194*k,.104,Metal,8);
            }
        }
        if(!Cab(n))main.Block(At(x,0.,.407),{l-.35,1.69,.42},.06,Iron,Angle);
        save(Part(n,Bed));
        if(Cab(n))
        {
            const Vec end=At(s*Half,0.,0.);
            Mass(end+Up*1.478,{.152,2.*Width,1.173},red,Angle);
            const Vec lens=end+d*s*.092+Up*1.562;
            main.Tube(lens,lens+d*s*.192,.211,Iron,10,.174);
            main.Tube(lens+d*s*.194,lens+d*s*.211,.147,Dust,10);
            main.Box(end+Up*.538+d*s*.16,{.315,1.34,.176},Tar,Angle);
            save(Nose(n));
            main.Box(end+Up*2.976,{.149,2.*Width,.335},Paper,Angle);
            for(double y:{-Width+.06,0.,Width-.06})
                Mass(end+r*y+Up*2.435,{.135,.126,.87},Lintel,Angle);
            save(Screen(n));
        }
        for(double k:{-1.,1.})
        {
            if(Cab(n))
            {
                for(int i=0;i<4;++i)
                    Mass(At(s*(Half-.746),k*(Width+.84-i*.221),.10+.206*i),{1.324,.235,.202},Iron,Angle);
            }
            else
            {
                Mass(At(x,k*Width,1.385),{l,.143,.99},red,Angle);
                main.Box(At(x,k*(Width+.014),1.877),{l,.191,.123},Paper,Angle);
                for(int j=0;j<2;++j)
                {
                    const double a=Edges[n]+j*l*.5,b=a+l*.5;
                    // Two half mullions meet at each break.
                    Mass(At(a+(j?0.:.029),k*Width,2.402),{j?.115:.058,.126,.998},Lintel,Angle);
                    if(((n-1)*2+j)%3!=2)
                    {
                        const Vec t=At(a+.062,k*Width,1.942),u=At(b-.059,k*Width,1.942),v=t+Up*(j?.319:.681);
                        main.Tri(t,u,v,0x455658);
                        main.Tri(v,u,t,0x44575b);
                    }
                    main.Box(At((a+b)*.5,k*(Width-.352),1.144),{l*.5-.04,.46,.128},0x78583f,Angle);
                    main.Box(At(a+.089,k*(Width-.365),1.414),{.123,.48,.834},0x654733,Angle);
                }
                Mass(At(Edges[n+1]-.029,k*Width,2.402),{.058,.126,.998},Lintel,Angle);
                if(n==2)main.Lettering(At(x,k*(Width+.084),1.206),r*k,"17",.37,Paper);
            }
            save(Part(n,k<0.?Left:Right));
        }
        const double cap=Cab(n)?s*.105:0.;
        Mass(At(x+cap*.5,0.,3.244),{l+std::abs(cap),2.*Width+.26,.208},0x394045,Angle);
        main.Block(At(x-(Cab(n)?s*.1575:0.),0.,3.451),{l-(Cab(n)?.315:0.),2.*Width-.27,.258},.106,0x545551,Angle);
        for(double k:{-1.,1.})main.Box(At(x,k*Width,3.028),{l,.174,.285},Paper,Angle);
        if(n==2)
        {
            main.Box(At(0.,0.,3.639),{1.017,.781,.164},Tar,Angle);
            for(double k:{-1.,1.})
            {
                main.Beam(At(.12,k*.317,3.681),At(1.93,k*.41,4.74),.075,.076,Iron);
                main.Beam(At(1.93,k*.41,4.74),At(-.44,k*.516,5.646),.075,.076,Iron);
            }
            main.Beam(At(-.44,-.86,5.646),At(-.44,.86,5.646),.137,.079,Iron);
        }
        save(Part(n,Lid));
    }
}
}
