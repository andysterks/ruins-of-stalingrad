#include "Play/Tram.h"
#include "Play/Breakage.h"

namespace Volga::Breakage
{
Tram::Damage StrikeCar(Tram::Mask previous,const Target& hit)
{
    using namespace Tram;
    Damage damage{previous};
    auto gone=[&](int id){return Tram::Gone(previous|damage.added,id);};
    for(int drop=0;drop<hit.Count();++drop)
    {
        const Vec p=Local(hit.At(drop));
        const bool charge=hit.source==Source::Charge;
        const bool dive=hit.source==Source::Dive;
        const bool gun=hit.source==Source::Artillery;
        const int support=hit.support-Amount;
        const bool attached=drop==0 && support>=0 && support<Count;
        if(!attached && (std::abs(p.x)>Half+2.45 || std::abs(p.y)>Tram::Width+2.45 || p.z>4.31))continue;
        const int time=drop*hit.Gap();
        const auto tear=[&](int id){
            if(gone(id))return;
            damage.added|=Bit(id);
            damage.tick[id]=time;
        };
        const auto collapse=[&](int bay){
            for(auto panel:{Bed,Left,Right,Lid})tear(Part(bay,panel));
            if(Cab(bay)){tear(Nose(bay));tear(Screen(bay));}
        };
        const int n=attached?Tram::Bay(support):Section(p.x);
        const auto nearSide=p.y<0.?Left:Right;
        const bool direct=attached || (std::abs(p.x)<Half+.17 && std::abs(p.y)<Tram::Width+.17 &&
            p.z>.24 && p.z<3.81);
        if(charge && attached)
        {
            // A charge on a window takes its seats and sill with it. A
            // charge under the footboard severs that entire frame.
            if(support==Part(n,Bed))collapse(n);
            else
            {
                tear(support);
                if(Cab(n) && support==Nose(n))tear(Screen(n));
            }
        }
        else if(direct)
        {
            if(dive)
            {
                collapse(n);
                // The roof peels back beyond the hole in the chassis.
                // The far side of the neighbouring coach can still stop fire.
                for(int j:{n-1,n+1})if(j>=0 && j<Tram::Bays)
                {
                    const double away=std::abs(Mid(j)-p.x);
                    if(away<3.56)tear(Part(j,Lid));
                    if(away<2.92)tear(Part(j,nearSide));
                    if(away<1.58)collapse(j);
                }
            }
            else if(hit.source==Source::Mortars)
            {
                if(gone(Part(n,Lid)))tear(Cab(n)?Screen(n):Part(n,nearSide));
                else tear(Part(n,Lid));
            }
            else if(hit.source==Source::Pass || gone(Part(n,Lid)) || p.z<1.)collapse(n);
            else
            {
                tear(Part(n,Lid));
                tear(Cab(n)?Screen(n):Part(n,nearSide));
            }
        }
        else
        {
            const double end=std::max(0.,std::abs(p.x)-Half);
            const double side=std::max(0.,std::abs(p.y)-Tram::Width);
            const double range=dive?2.33:gun?1.06:hit.source==Source::Pass?1.43:charge?.71:0.;
            if(!range || end*end+side*side>range*range || p.z>3.87)continue;
            if(Cab(n) && end>side){tear(Nose(n));tear(Screen(n));}
            else tear(Part(n,nearSide));
            if(dive && side<1.58)tear(Part(n,Lid));
        }
        // The end roof hangs off the windscreen. The three saloon roofs
        // are carried by the left or right pillars in their own section.
        for(int i=0;i<Tram::Bays;++i)
            if(Cab(i)?gone(Screen(i)):(gone(Part(i,Left))&&gone(Part(i,Right))))tear(Part(i,Lid));
    }
    return damage;
}
}
