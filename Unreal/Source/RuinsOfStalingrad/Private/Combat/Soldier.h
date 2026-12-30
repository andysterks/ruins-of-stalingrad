#pragma once

#include "Combat/Surface.h"
#include "Art/FigureKit.h"
#include <array>

namespace Arsenal
{
constexpr int32 Population=24;
constexpr int32 PerUniform=Population/2;
constexpr double PhysicsStep=1./120.;

struct FPost
{
    FVector Base=FVector::ZeroVector;
    double Heading=0., Phase=0., Patrol=0.;
    bool Crouch=false;
};

enum class EWound : uint8 { None, Arm, Leg, Chest, Head, Blast };
EWound Region(int32 bone);

struct FSoldier
{
    // A pin at each end of a rigid segment. The four sockets remain
    // on the tunic even when a limb is released by a nearby explosion.
    enum EPin { WaistL,WaistR,CollarL,CollarR,Pack,Crown,
        Shoulder,Elbow,Wrist,Hip,Knee,Ankle,Toe,
        Stride=Toe-Shoulder+1, Butt=Toe+Stride+1,Barrel,Total };
    struct FPin
    {
        FVector P=FVector::ZeroVector,V=FVector::ZeroVector;
    };
    std::array<FTransform,Volga::PieceCount> Pose;
    std::array<FPin,Total> Pins;
    FPost Post;
    FVector LastPush=FVector::ZeroVector,WalkVelocity=FVector::ZeroVector;
    int32 Life=100,LastPart=-1;
    int32 Broken=0;
    double Clock=0.,SinceHit=10.,Active=0.,Rest=0.,PreviousStride=0.;
    double IdleDt=0.,Alarm=0.;
    bool Moving=false,Visible=true,Olive=false,HadContact=false;
    EWound Wound=EWound::None;
    bool Alive() const {return Life>0;}
    bool Loose(int side,bool leg) const {return (Broken&(1<<(side*2+int(leg))))!=0;}
    void Spawn(const FPost& at,bool brown);
    void Stand(double dt);
    void Strike(int32 part,FVector point,FVector direction);
    void Explode(FVector source,double distance,double power,int32 exposed);
    bool StepFall(const FSurface& site);
    void PoseFromPins();
    void Part(int32 id,FVector a,FVector b,double length);
    void Collapse(FVector impulse,bool head);
private:
    void Torso(FVector& root,FQuat& turn) const;
    void Constrain();
};
}
