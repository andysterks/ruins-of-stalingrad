#include "Desk/HouseSite.h"
#include "Desk/FieldScene.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Breakage;

void FHouseSite::Sortie(double t)
{
    const auto p=Unreal(Fall.strike.point);
    const FVector g(0.,0.,-4.905);
    const auto twin=[&](){
        (Volga::Play::Team(Trial.author)==1?Soviet:Pair).Set(0,FTransform(Heading,Craft));
        const auto r=Heading.Quaternion();
        for(int i=0;i<2;++i)
            Prop.Set(i,FTransform(r*FQuat(FVector::ForwardVector,t*(98.+i*13.)),
                Craft+r.RotateVector({3.193,i?3.417:-3.417,.081}),FVector(1.1)));
    };
    Plane.Hide(0);Pair.Hide(0);Soviet.Hide(0);Prop.Hide(0);Prop.Hide(1);Bag.Hide(0);
    for(int i=0;i<Drops;++i)Bomb.Hide(i);
    if(Fall.strike.source==Source::Charge)
    {
        if(t<0.)
        {
            const auto normal=Unreal(Fall.strike.normal);
            const auto rot=normal.IsNearlyZero()?FRotator(0.,90.,0.):normal.Rotation();
            Bag.Set(0,FTransform(rot,p));
        }
    }
    else if(IsBarrage(Fall.strike.source))
    {
        // A single shell is in the last half-second of its arc at a time.
        const bool heavy=Fall.strike.source==Source::Artillery;
        for(int i=0;i<Fall.strike.Count();++i)
        {
            const double dt=t-i*Fall.strike.Gap()*.02;
            if(dt>=0. || dt<-.48)continue;
            const double approach=heavy?18.:4.;
            const FVector v(Volga::Play::Team(Trial.author)?-approach:approach,.64,heavy?-61.:-46.);
            const auto end=Unreal(Fall.strike.At(i));
            Bomb.Set(0,FTransform((v+2.*g*dt).Rotation(),end+v*dt+g*dt*dt,FVector(heavy?.44:.274)));
        }
    }
    else if(Fall.strike.source==Source::Pass)
    {
        const FVector q=Unreal(Fall.strike.At(1));
        const double gap=Interval*.02;
        const auto forward=(q-p).GetSafeNormal2D();
        const auto v=forward*(FVector::Dist2D(p,q)/gap);
        const double height=38.;
        Heading=v.Rotation();
        Heading.Roll=3.;
        Craft=p+v*t+FVector(0.,0.,height+1.06-p.Z);
        if(t<2.8)twin();
        for(int i=0;i<Drops;++i)
        {
            const double clock=t-i*gap;
            if(clock>=0.)continue;
            const Vec end=Fall.strike.At(i);
            const double tf=std::sqrt((height-end.z)/4.905);
            const double time=FMath::Max(.0,clock+tf);
            // Give every casing its own rack and keep the separation
            // through release. The recorded impact points and times stay exact.
            const double rack=RackPosition(i);
            const auto drift=v-forward*(rack/tf);
            auto loc=Unreal(end)+clock*v+forward*(rack*(1.-time/tf));
            loc.Z=height-4.905*time*time;
            Bomb.Set(i,FTransform((drift+g*2.*time).Rotation(),loc,FVector(.658)));
        }
    }
    else
    {
        const FVector delta=Unreal(Fall.strike.dive).GetSafeNormal2D();
        const FVector v=delta*24.9+FVector(0.,0.,-35.);
        const double release=1.81;
        auto start=p-v*release-g*Square(release);
        const double u=t+release;
        const double alpha=Clamp(u/1.596);
        Craft=start+v*u+(.798*Square(alpha)+FMath::Max(.0,u-1.596))*(delta*21.+FVector(0.,0.,40.5));
        Heading=(v+(delta*21.+FVector(0.,0.,40.5))*alpha).Rotation();
        Heading.Roll=-11.-24.*alpha;
        const auto mount=Heading.Quaternion();
        Craft+=mount.RotateVector({0.,0.,1.22});
        if(t<2.41 && Volga::Play::Team(Trial.author)==1)twin();
        else if(t<2.41)
        {
            Plane.Set(0,FTransform(mount,Craft));
            Prop.Set(0,FTransform(mount*FQuat(FVector::ForwardVector,t*107.),Craft+mount.RotateVector({3.846,0.,.044})));
        }
        if(t<0.)Bomb.Set(0,FTransform(u<0.?Heading:(v+g*2.*u).Rotation(),u<0.?
            Craft-mount.RotateVector({0.,0.,1.22}):start+v*u+g*Square(u)));
    }
    Plane.Flush();Pair.Flush();Soviet.Flush();Prop.Flush();Bomb.Flush();Bag.Flush();
}
}
