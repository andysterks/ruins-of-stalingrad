#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;

void FHouseSite::PlacementView(FGame& game)
{
    for(int worker=0;worker<Players;++worker)
    {
        if(worker==game.Slot || !Trial.planting[worker].ticks){Kit.Hide(worker);continue;}
        const auto& job=Trial.planting[worker];
        const auto& actor=game.Picture->display.men[worker];
        const double t=job.ticks*TickTime;
        const Vec satchel=actor.pos+Direction(actor.yaw)*.36+Up*.66;
        const Vec at=satchel+(job.mark.point-satchel)*Smooth(.07,1.14,t);
        const auto face=Unreal(job.mark.normal).Rotation();
        Kit.Set(worker,FTransform(face,Unreal(at)));
    }
    Kit.Flush();
    if(!Holding || !Trial.planting[game.Slot].ticks)
    {
        if(ShowingHands)
        {
            for(auto& hand:Hands){hand.Hide(0);hand.Flush();}
            Sleeves.Hide(0);Sleeves.Hide(1);Sleeves.Flush();
            if(!Ordered || Fall.strike.source!=Breakage::Source::Charge || Clock>=0.)
            {
                Bag.Hide(0);
                Bag.Flush();
            }
            ShowingHands=false;
        }
        return;
    }

    // The bag comes from the player's kit, then stays registered to the
    // original hit, even if the player shifts their gaze during the hold.
    const auto& mark=Trial.planting[game.Slot].mark;
    const double t=Trial.planting[game.Slot].ticks*TickTime;
    const double lift=Smooth(.12,1.12,t);
    const double lock=Smooth(.65,1.49,t);
    const auto eye=game.Owner.Eye*.01;
    const auto view=game.Owner.Look.Quaternion();
    const auto normal=Unreal(mark.normal);
    auto angle=normal.Rotation();
    angle.Roll=11.*(1.-lock)+.81*std::sin(7.*t)*lock*(1.-Smooth(4.,4.53,t));
    const auto face=angle.Quaternion();
    const auto wall=Unreal(mark.point);
    const double reach=FVector::Dist(wall,eye);
    const auto raised=eye+(wall-eye)*FMath::Min(1.,.83/reach);
    const auto pos=FMath::Lerp(raised,wall,lock)-FVector::UpVector*(.83*(1.-lift));
    Bag.Set(0,FTransform(face,pos));
    Bag.Flush();
    ShowingHands=true;

    // Reproject both wrists into the same short first-person space as the
    // rifle. Separate tapered sleeves join the moving wrists to the elbows.
    const double span=FMath::Max(.35,FVector::Dist(pos,eye));
    const double scale=FMath::Clamp(span*1.06,.8,2.24);
    constexpr double armScale=.27;
    for(int i=0;i<2;++i)
    {
        const double side=i?-1.:1.;
        const double beat=t-(i?3.62:1.58);
        const double grip=Smooth(-.61,-.09,beat)*(1.-Smooth(.25,.74,beat));
        const double tug=Smooth(-.13,.13,beat)*(1.-Smooth(.13,.52,beat));
        const double release=Smooth(i?4.38:4.52,i?4.89:5.,t);
        const double reachUp=i?Smooth(1.63,2.67,t)*(1.-Smooth(2.89,3.63,t)):0.;
        const double y=.232-.043*grip+.035*scale-.058*reachUp;
        const double z=-.04-.084*scale+.052*grip-.068*tug+.124*reachUp+.007*std::cos(5.*t+i);
        const FVector contact=pos+face.RotateVector({.147+.055*scale,side*y,z});
        const FVector wrist=(contact-eye)/scale+view.RotateVector({-.21*release,-side*.097*release,-.51*release});
        const FVector elbow=view.RotateVector({.19,-side*(.387+.046*grip),-.343+.025*reachUp});
        const auto axis=wrist-elbow;
        const auto turn=FRotator(12.+9.*grip,side*4.,side*(-9.-17.*grip-12.*reachUp));
        const auto hand=face*turn.Quaternion();
        Hands[i].Set(0,FTransform(hand,eye+wrist*armScale,FVector(armScale)));
        Hands[i].Flush();
        Sleeves.Set(i,FTransform(axis.Rotation(),eye+elbow*armScale,FVector(axis.Size(),1.,1.)*armScale));
    }
    Sleeves.Flush();
}
}
