#include "Combat/Soldier.h"
#include "Math/RotationMatrix.h"

namespace Arsenal
{
using namespace Volga;
namespace
{
FVector Joint(FVector origin,FVector tip,FVector pole,double l1,double l2)
{
    const FVector delta=tip-origin;
    const FVector axis=delta.GetSafeNormal();
    const double d=Clamp(delta.Size(),FMath::Abs(l1-l2)+.0001,l1+l2-.0001);
    const double u=(d*d+l1*l1-l2*l2)/(2.*d);
    return origin+u*axis+FVector::VectorPlaneProject(pole,axis).GetSafeNormal()*
        std::sqrt(FMath::Max(0.,l1*l1-u*u));
}
}
EWound Region(int32 bone)
{
    if(bone==Helmet) return EWound::Head;
    if(bone<Thigh) return EWound::Chest;
    return (bone-Thigh)%SideCount>=Sleeve-Thigh?EWound::Arm:EWound::Leg;
}
void FSoldier::Part(int32 id,FVector a,FVector b,double length)
{
    const auto d=b-a;
    Pose[id]=FTransform(FQuat::FindBetweenNormals(-FVector::UpVector,d.GetSafeNormal(1.e-10,-FVector::UpVector)),
        a,FVector(1.,1.,d.Size()/length));
}
void FSoldier::Spawn(const FPost& at,bool brown)
{
    *this=FSoldier();
    Post=at;
    Olive=brown;
    Stand(0.);
}

void FSoldier::Stand(double dt)
{
    // Each living pose supplies the actual ray targets and the starting
    // points for a collapse. A struck guard never switches to a reference pose.
    Clock+=dt;
    SinceHit+=dt;
    Alarm=FMath::Max(0.,Alarm-dt);
    const double t=Clock+Post.Phase;
    const double breath=std::sin(2.18*t);
    const double recoil=Smooth(0.,.065,SinceHit)*(1.-Smooth(.09,.82,SinceHit));
    const bool limp=Wound==EWound::Leg;
    const bool grasp=Wound==EWound::Arm;
    const double low=Post.Crouch?.91:FMath::Max(.58*Smooth(.0,.46,Alarm),
        (limp?.61:.19)*Smooth(.0,.18,SinceHit)*(1.-Smooth(.72,2.21,SinceHit)));
    const double track=std::sin(.79*t),speed=.79*Post.Patrol*std::cos(.79*t);
    const double shift=Post.Patrol*track;
    const double pace=Clamp(FMath::Abs(speed)*1.33);
    const double step=shift*Pi/.61;
    const double stride=std::sin(step)*pace;
    const double turn=Post.Patrol>0.?180.*Smooth(-.4,.4,-std::cos(.79*t)):0.;
    const FQuat line(FVector::UpVector,Post.Heading);
    const FQuat yaw=line*FRotator(0.,turn,0.).Quaternion();
    const FVector feet=Post.Base+line.RotateVector({shift,0.,0.});
    WalkVelocity=line.RotateVector({speed,0.,0.});
    const double bow=(Wound==EWound::Chest?19.:9.)*recoil;
    const double side=LastPart>=Thigh+SideCount?1.:-1.;
    const auto shove=yaw.UnrotateVector(LastPush);
    const FVector root=feet+yaw.RotateVector({-.032-.061*low,.018*stride,
        .935-.38*low-.017*pace*(1.+std::cos(2.*step))-.099*recoil})+LastPush*.075*recoil;
    const FQuat trunk=yaw*FRotator(-5.-24.*low-.7*breath+bow*shove.X,
        9.+stride*4.+(grasp?side*22.:10.*shove.Y)*recoil,shove.Y*bow+(limp?side*12.*recoil:0.)).Quaternion();
    auto socket=[&](FVector q){return root+trunk.RotateVector(q);};
    Pose[Tunic]=FTransform(trunk,root);
    const FQuat head=yaw*FRotator(-3.+breath-12.*recoil,14.*std::sin(t*.74),6.*recoil*side).Quaternion();
    const FVector neck=socket({.015,0.,.58});
    Pose[Helmet]=FTransform(head,neck);
    Pins[Crown].P=neck+head.RotateVector({.017,0.,.162});
    Pins[Pack].P=socket({-.222,0.,.295});
    const double drop=grasp?Smooth(0.,.11,SinceHit)*(1.-Smooth(.66,1.64,SinceHit)):0.;
    const FQuat rifle=yaw*FRotator(-16.+breath*.74-21.*drop-8.*recoil,-30.+5.*stride-10.*low,-7.-23.*drop).Quaternion();
    const FVector bore=socket({.08,.151,.379+.004*breath-.118*drop})+rifle.RotateVector({.232,0.,.073});
    Pose[LongGun]=FTransform(rifle,bore);
    Pins[Butt].P=bore+rifle.RotateVector({-.231,0.,-.072});
    Pins[Barrel].P=bore+rifle.RotateVector({1.043,0.,0.});

    for(int i=0;i<2;++i)
    {
        const int n=i*SideCount,k=i*Stride;
        const double s=i?1.:-1.;
        const FVector hip=socket({0.,s*.106,0.});
        const double swing=FMath::Max(.0,-s*std::cos(step))*pace;
        const FVector offset=FVector(-s*.077*(1.-pace),s*(.13+.056*low),.09+.089*swing);
        const FVector ankle=feet+yaw.RotateVector(offset)+line.RotateVector({s*.273*stride,0.,0.});
        const FVector knee=Joint(hip,ankle,yaw.RotateVector({1.,s*(.21+.52*low),0.}),.445,.43);
        Pins[WaistL+i].P=Pins[Hip+k].P=hip;
        Pins[Knee+k].P=knee;
        Pins[Ankle+k].P=ankle;
        Part(Thigh+n,hip,knee,.445);
        Part(Shin+n,knee,ankle,.43);
        const FQuat boot=yaw*FRotator(-17.*swing,s*(9.+8.*low),0.).Quaternion();
        Pose[Boot+n]=FTransform(boot,ankle);
        Pins[Toe+k].P=ankle+boot.RotateVector({.154,0.,-.03});

        const FVector shoulder=socket({.006,s*.218,.442});
        FVector hand=bore+rifle.RotateVector(i?FVector(.07,.02,-.06):FVector(.32,-.017,-.07));
        if(grasp && side==s) hand=FMath::Lerp(hand,socket({.169,s*.241,.041}),drop);
        const FVector wrist=hand+rifle.RotateVector({-.032,s*.012,-.012});
        const FVector elbow=Joint(shoulder,wrist,yaw.RotateVector({-.54,s*.62,-1.}),.305,.264);
        Pins[CollarL+i].P=Pins[Shoulder+k].P=shoulder;
        Pins[Elbow+k].P=elbow;
        Pins[Wrist+k].P=wrist;
        Part(Sleeve+n,shoulder,elbow,.305);
        Part(Forearm+n,elbow,wrist,.264);
        Pose[Hand+n]=FTransform(rifle,hand);
    }
}
}
