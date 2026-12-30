#include "Combat/Soldier.h"
#include "Math/RotationMatrix.h"

namespace Arsenal
{
using namespace Volga;

void FSoldier::Collapse(FVector impulse,bool head)
{
    // Remove support under the body. Carry a moving soldier's velocity
    // through the fall, with a small asymmetry as the knees give way.
    Life=0;
    Moving=true;
    Active=Rest=0.;
    const auto forward=Pose[Tunic].GetUnitAxis(EAxis::X);
    const auto side=Pose[Tunic].GetUnitAxis(EAxis::Y);
    const double bias=std::sin(Post.Phase)>.0?.41:-.41;
    for(int i=0;i<Total;++i)
    {
        FVector v=WalkVelocity+side*bias;
        if(i<=Pack)
        {
            v+=(i<CollarL?-.16:.61)*forward+impulse*(i<CollarL?.16:.46);
            v.Z-=.39;
        }
        else if(i==Crown) v+=impulse*(head?1.18:.87)+forward*.87;
        else if(i>=Butt) v+=side*(i==Butt?.74:-.53)+forward*(i==Butt?.84:.58);
        else
        {
            const int part=(i-Shoulder)%Stride;
            if(part>=Ankle-Shoulder) v*=.25;
            else if(part==Knee-Shoulder) v+=forward*.73;
            else if(part==Wrist-Shoulder) v+=(Pins[i].P-Pins[Pack].P)*.61;
            else v+=impulse*.38;
        }
        Pins[i].V=v;
    }
}
void FSoldier::Strike(int32 part,FVector point,FVector direction)
{
    const auto wound=Region(part);
    const bool head=wound==EWound::Head;
    if(!Alive())
    {
        // A second hit disturbs the existing pose without a second death.
        double nearest=1.e8;
        int index=Crown;
        for(int i=0;i<Butt;++i)
        {
            const double d=FVector::DistSquared(Pins[i].P,point);
            if(d<nearest) { nearest=d;index=i; }
        }
        Pins[index].V+=direction*1.58+FVector(0.,0.,.31);
        Moving=true;
        Active=Rest=0.;
        return;
    }
    Wound=wound;
    LastPart=part;
    LastPush=direction;
    SinceHit=0.;
    Life-=head?100:wound==EWound::Chest?80:wound==EWound::Leg?47:39;
    if(Life<=0) Collapse(direction*(head?.69:1.06),head);
}
void FSoldier::Explode(FVector source,double distance,double power,int32 exposed)
{
    if(power<=0. || !exposed) return;
    const FVector push=(Pins[Pack].P-source).GetSafeNormal(.00001,FVector::UpVector);
    const bool standing=Alive();
    if(standing)
    {
        LastPush=push;
        LastPart=Tunic;
        Wound=EWound::Blast;
        SinceHit=0.;
        Life-=FMath::Max(1,FMath::RoundToInt(power*164.));
        if(Life>0) return;
        Collapse(push*.52,false);
    }
    Active=Rest=0.;
    Moving=true;
    // Only exposed limbs close to the burst can separate. Each keeps its
    // own upper and lower joint constraints, surface contacts and momentum.
    if(distance<2.16 && power>=.73)
    {
        int closest=-1;
        double shortest=1.e6;
        for(int i=0;i<4;++i)
        {
            if(!(exposed&(1<<i))) continue;
            const int pin=(i%2?Knee:Elbow)+(i/2)*Stride;
            const double d=FVector::Dist(Pins[pin].P,source);
            if(d<shortest) {closest=i;shortest=d;}
            if(d<1.55) Broken|=1<<i;
        }
        if(closest>=0) Broken|=1<<closest;
    }
    for(int i=0;i<Total;++i)
    {
        auto& b=Pins[i];
        const FVector away=(b.P-source).GetSafeNormal(.0001,FVector::UpVector);
        const int chain=i>=Shoulder && i<Butt?2*((i-Shoulder)/Stride)+int((i-Shoulder)%Stride>=Hip-Shoulder):-1;
        const bool free=(chain>=0 && (Broken&(1<<chain))) || i>=Butt;
        const double scatter=free?1.8:.31;
        const FVector side=FVector::CrossProduct(away,FVector::UpVector);
        b.V+=power*(away*(free?5.73:2.69)+FVector(0.,0.,free?3.41:1.75)+
            side*(scatter*std::sin(4.64*i+Post.Phase)));
        b.V=b.V.GetClampedToMaxSize(10.2);
    }
}

void FSoldier::Torso(FVector& root,FQuat& turn) const
{
    const FVector lo=(Pins[WaistL].P+Pins[WaistR].P)*.5;
    const FVector hi=(Pins[CollarL].P+Pins[CollarR].P)*.5;
    const auto right=Pins[CollarR].P-Pins[CollarL].P+Pins[WaistR].P-Pins[WaistL].P;
    turn=FRotationMatrix::MakeFromZY(hi-lo,right).ToQuat();
    root=(lo+hi)*.5-turn.RotateVector({.003,0.,.221});
}
void FSoldier::Constrain()
{
    FVector root;
    FQuat turn;
    const auto joint=[&](int a,int b,double length,double share=.5)
    {
        const FVector delta=Pins[b].P-Pins[a].P;
        const auto correction=delta*(1.-length/FMath::Max(.00001,delta.Size()));
        Pins[a].P+=correction*share;
        Pins[b].P-=correction*(1.-share);
    };
    // The pack forms a tetrahedron with either shoulder and both hips.
    // Symmetric distance corrections let a pack landing turn the chest
    // without manufacturing linear momentum or torque each iteration.
    joint(WaistL,WaistR,.212);
    joint(CollarL,CollarR,.436);
    for(int s=0;s<2;++s)
    {
        joint(WaistL+s,CollarL+s,std::sqrt(.006*.006+.112*.112+.442*.442));
        joint(WaistL+s,CollarR-s,std::sqrt(.006*.006+.324*.324+.442*.442));
        joint(WaistL+s,Pack,std::sqrt(.222*.222+.106*.106+.295*.295));
        joint(CollarL+s,Pack,std::sqrt(.228*.228+.218*.218+.147*.147));
    }
    Torso(root,turn);
    const FVector neck=root+turn.RotateVector({.015,0.,.58});
    const FVector up=turn.GetAxisZ();
    FVector nod=(Pins[Crown].P-neck).GetSafeNormal(1.e-8,up);
    // Allow the neck to flex without stretching away from the collar.
    const double dot=nod|up;
    if(dot<.48)
        nod=.48*up+.87727*(nod-up*dot).GetSafeNormal(1.e-8,turn.GetAxisX());
    const FVector pull=Pins[Crown].P-(neck+nod*.163);
    Pins[Crown].P-=pull*.78;
    for(int side=0;side<2;++side)
    {
        const int k=side*Stride;
        auto& hip=Pins[WaistL+side].P;
        auto& arm=Pins[CollarL+side].P;
        arm+=pull*.11;
        const auto pin=[&](int i,FVector& anchor)
        {
            anchor+=(Pins[i].P-anchor)*.285;
            Pins[i].P=anchor;
        };
        if(!Loose(side,false)) pin(Shoulder+k,arm);
        if(!Loose(side,true)) pin(Hip+k,hip);
        joint(Shoulder+k,Elbow+k,.305,.41);
        joint(Elbow+k,Wrist+k,.264);
        joint(Hip+k,Knee+k,.445,.41);
        joint(Knee+k,Ankle+k,.43);
        joint(Ankle+k,Toe+k,.157,.29);
        // The sole has a toe contact of its own. Limit its hinge and
        // prevent a folded leg from driving the foot through the pelvis.
        const double reach=(Pins[Toe+k].P-Pins[Knee+k].P).Size();
        if(reach<.385||reach>.546) joint(Knee+k,Toe+k,Clamp(reach,.385,.546),.18);
        if(FVector::DistSquared(Pins[Hip+k].P,Pins[Ankle+k].P)<.22*.22) joint(Hip+k,Ankle+k,.22);
        if(!Loose(side,true))
        {
            // A knee can bend into the chest, but cannot cross the
            // shoulder or fold straight backwards through the pack.
            if(FVector::DistSquared(arm,Pins[Knee+k].P)<Square(.39)) joint(CollarL+side,Knee+k,.39,.19);
            if(FVector::DistSquared(Pins[Pack].P,Pins[Knee+k].P)<Square(.58)) joint(Pack,Knee+k,.58,.21);
            if(FVector::DistSquared(arm,Pins[Ankle+k].P)<Square(.68)) joint(CollarL+side,Ankle+k,.68,.21);
        }
    }
    auto separate=[&](int i,int j,double gap) {
        if(FVector::DistSquared(Pins[i].P,Pins[j].P)<Square(gap)) joint(i,j,gap);
    };
    for(int k:{0,int(Stride)})
    {
        separate(Crown,Elbow+k,.209);
        separate(Crown,Wrist+k,.167);
        separate(Pack,Wrist+k,.208);
        separate(CollarL+k/Stride,Wrist+k,.218);
        separate(WaistL+k/Stride,Elbow+k,.216);
    }
    separate(Knee,Knee+Stride,.212);
    separate(Ankle,Ankle+Stride,.185);
    separate(Knee,Ankle+Stride,.189);
    separate(Knee+Stride,Ankle,.189);
    joint(Butt,Barrel,1.276);
}
bool FSoldier::StepFall(const FSurface& site)
{
    if(!Moving) return false;
    constexpr double radius[]={.134,.134,.132,.132,.128,.132,
        .096,.081,.058,.117,.098,.085,.048,
        .096,.081,.058,.117,.098,.085,.048,.047,.024};
    static_assert(UE_ARRAY_COUNT(radius)==Total);
    FVector old[Total],normal[Total];
    bool touch[Total]={};
    double energy=0.;
    for(int i=0;i<Total;++i)
    {
        FPin& b=Pins[i];
        old[i]=b.P;
        b.V.Z-=9.81*PhysicsStep;
        if(i<Butt) energy+=b.V.SizeSquared();
        b.P+=b.V*PhysicsStep;
        // Swept contact for the narrow barrel, boot tips and fast debris.
        const FVector path=b.P-old[i];
        if(path.SizeSquared()>Square(radius[i]*.65))
        {
            FContact hit{path.Size()+radius[i]};
            const auto dir=path.GetSafeNormal();
            if(site.Trace(old[i],dir,hit))
            {
                normal[i]=hit.Normal;
                const auto face=old[i]+dir*hit.Distance;
                b.P+=hit.Normal*FMath::Max(0.,radius[i]-((b.P-face)|hit.Normal));
                touch[i]=true;
            }
        }
    }
    for(int iteration=0;iteration<6;++iteration)
    {
        Constrain();
        if(iteration==2||iteration==5)
            for(int i=0;i<Total;++i)
                if(site.PushOut(Pins[i].P,radius[i],normal[i])) touch[i]=true;
    }
    double speed=0.;
    bool landed=false;
    for(int i=0;i<Total;++i)
    {
        auto& b=Pins[i];
        const double falling=b.V.Z;
        FVector v=(b.P-old[i])/PhysicsStep;
        if(touch[i])
        {
            const FVector n=normal[i];
            const double hit=FMath::Max(0.,-(n|b.V));
            const bool hard=i>=Butt || i==Crown;
            const double spring=hit<.86?0.:hard?.32:.18;
            v=FVector::VectorPlaneProject(v,n)*(hard?.845:.71)+n*(spring*hit);
            if(i<=Crown && falling<-1.5) landed=true;
        }
        b.V=v.GetClampedToMaxSize(11.)*.997;
        if(i<Butt) speed+=b.V.SizeSquared();
    }
    // Projecting out of interpenetrating geometry should never inject
    // energy into the skeleton. The loose weapon has separate contacts.
    if(speed>energy)
    {
        const double damping=std::sqrt(energy/speed);
        for(int i=0;i<Butt;++i) Pins[i].V*=damping;
        speed=energy;
    }
    speed+=Pins[Butt].V.SizeSquared()+Pins[Barrel].V.SizeSquared();
    Active+=PhysicsStep;
    Rest=(speed < double(Total)*.16*.16)?Rest+PhysicsStep:0.;
    if(Rest>.26 || Active>5.2)
    {
        Moving=false;
        for(auto& pin:Pins) pin.V=FVector::ZeroVector;
    }
    if(!landed || HadContact) return false;
    HadContact=true;
    return true;
}
void FSoldier::PoseFromPins()
{
    FVector root;
    FQuat turn;
    Torso(root,turn);
    Pose[Tunic]=FTransform(turn,root);
    const FVector neck=root+turn.RotateVector({.015,0.,.58});
    const auto upright=turn.RotateVector({.017,0.,.162}).GetSafeNormal();
    const auto tilt=FQuat::FindBetweenNormals(upright,(Pins[Crown].P-neck).GetSafeNormal(1.e-8,upright));
    Pose[Helmet]=FTransform(tilt*turn,neck);
    const FVector gunAxis=Pins[Barrel].P-Pins[Butt].P;
    const FQuat gun=FRotationMatrix::MakeFromXY(gunAxis,FVector::UpVector).ToQuat()*
        FRotator(-3.24,0.,0.).Quaternion();
    Pose[LongGun]=FTransform(gun,Pins[Butt].P-gun.RotateVector({-.231,0.,-.072}));
    for(int side=0;side<2;++side)
    {
        const int n=side*SideCount,k=side*Stride;
        const auto pt=[&](int i){return Pins[k+i].P;};
        Part(Thigh+n,pt(Hip),pt(Knee),.445);
        Part(Shin+n,pt(Knee),pt(Ankle),.43);
        const FQuat foot=FRotationMatrix::MakeFromXZ(pt(Toe)-pt(Ankle),pt(Knee)-pt(Ankle)).ToQuat();
        Pose[Boot+n]=FTransform(foot*FRotator(11.,0.,0.).Quaternion(),pt(Ankle));
        Part(Sleeve+n,pt(Shoulder),pt(Elbow),.305);
        Part(Forearm+n,pt(Elbow),pt(Wrist),.264);
        const FVector arm=(pt(Wrist)-pt(Elbow)).GetSafeNormal();
        Pose[Hand+n]=FTransform(FRotationMatrix::MakeFromXZ(arm,turn.GetAxisY()).ToQuat(),pt(Wrist)+arm*.026);
    }
}
}
