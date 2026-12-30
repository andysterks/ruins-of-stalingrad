#include "MovementStudy.h"
#include "Combat/Range.h"
#include "Desk/FieldScene.h"
#include "Art/FigureKit.h"
#include "RuinsMode.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"

namespace
{
// This rig is on the UE side of the metre/cm boundary. Joint distances,
// camera sweeps, ground samples and positions all use centimetres here.
double EaseTo(double value,double goal,double speed,double dt)
{
    return goal+(value-goal)*FMath::Exp(-speed*dt);
}
double Ramp(double x)
{
    x=FMath::Clamp(x,0.,1.);
    return x*x*(3.-2.*x);
}
FVector Hinge(const FVector& start,const FVector& end,const FVector& pole,double upper,double lower)
{
    const FVector delta=end-start;
    const double distance=FMath::Clamp(delta.Size(),FMath::Abs(upper-lower)+.01,upper+lower-.01);
    const FVector axis=delta.GetSafeNormal();
    const double along=(upper*upper-lower*lower+distance*distance)/(2.*distance);
    const FVector bend=FVector::VectorPlaneProject(pole,axis).GetSafeNormal();
    return start+axis*along+bend*FMath::Sqrt(FMath::Max(0.,upper*upper-along*along));
}
}

void ARuinsWalker::SetThirdPerson(bool enable)
{
    if(enable==bThirdPerson || !Site) return;
    if(enable && !Study)
    {
        // Build once on the first request. In a first-person session there
        // is no body to tick, skin, render or send to the physics scene.
        const auto kit=Volga::TailorUniform(true);
        Body.Reserve(Volga::PieceCount);
        for(const auto& part:kit) Body.Add(Site->MakePiece(*this,part));
        Study=MakeShared<FMovementStudy>();
    }
    bThirdPerson=enable;
    if(enable) { Study->Recenter(); Study->ResetPose(); }
    else for(const auto& part:Body) part->SetHiddenInGame(true);
    Intro=0.f;
    AreaNotice=0.f;
    InspectionHint=enable?6.f:0.f;
}

double FMovementStudy::StepLength(bool crouched,double speed)
{
    return crouched?50.:(67.+12.*Ramp((speed-115.)/164.)+39.*Ramp((speed-279.)/162.));
}

void FMovementStudy::Recenter()
{
    OrbitYaw=OrbitPitch=0.;
    Distance=352.;
}

void FMovementStudy::ResetPose()
{
    bFirst=true;
    bExterior=false;
    for(auto& shoe:Sole) shoe={};
}

void FMovementStudy::Follow(const ARuinsWalker& p,double dt)
{
    const FRotator control=p.GetControlRotation().GetNormalized();
    const double pitch=FMath::Clamp(-12.75+OrbitPitch+control.Pitch*.32,-67.,25.);
    Angle=FRotator(pitch,control.Yaw+OrbitYaw,0.);
    const FVector pivot=p.Feet()+FVector(0.,0.,94.-30.*Crouch-37.*Prone+p.FloorLag-p.Impact*.28);
    const double requested=Distance-20.*p.Zoom;
    // Test the sightline from just below the eyes so the default camera
    // clears the workbench and its radio. Keep the hips centred in frame.
    const FVector sight=pivot+FVector(0.,0.,65.-30.*Crouch-27.*Prone);
    const FVector wanted=pivot-Angle.Vector()*requested;
    FHitResult hit;
    const FCollisionQueryParams params(SCENE_QUERY_STAT(MovementCamera),false,&p);
    double allowed=requested;
    if(p.GetWorld()->SweepSingleByChannel(hit,sight,wanted,FQuat::Identity,
        ECC_Camera,FCollisionShape::MakeSphere(15.f),params))
        allowed=FMath::Max(0.,requested*hit.Time-2.);
    // Retract on contact in the current frame. Ease out when a doorway
    // clears. Hysteresis near the back of the head prevents camera flicker.
    Arm=bFirst?allowed:FMath::Min(allowed,EaseTo(Arm,allowed,10.,dt));
    bExterior=Arm>(bExterior?78.:95.)+65.*Prone;
    Camera=FMath::Lerp(sight,wanted,Arm/requested);
    if(bExterior) Angle=(pivot-Camera).Rotation();
    FOV=float(72.-5.*p.Zoom+19.*Ramp((265.-Arm)/141.));
}

void FMovementStudy::Update(ARuinsWalker& p,double dt)
{
    Crouch=1.-Ramp((p.EyeHeight-99.)/64.);
    Prone=FMath::Clamp((99.-p.EyeHeight)/(99.-Volga::Play::FlatEye*100.),0.,1.);
    Follow(p,dt);
    const bool show=bExterior && !p.bMenu && !p.bMap;
    if(bFirst || show!=bVisible)
    {
        for(const auto& part:p.Body) part->SetHiddenInGame(!show);
        bVisible=show;
    }
    if(show) Animate(p,dt);
    else for(auto& shoe:Sole) shoe.bFixed=false;
    bFirst=false;
}

void FMovementStudy::Animate(ARuinsWalker& p,double dt)
{
    const FVector feet=p.Feet();
    const FRotator aim=p.GetControlRotation().GetNormalized();
    const FQuat heading=FRotator(0.,aim.Yaw,0.).Quaternion();
    const auto position=[&](const FVector& local){return feet+heading.RotateVector(local);};
    const bool grounded=p.GetCharacterMovement()->IsMovingOnGround();
    const FVector velocity=heading.UnrotateVector(p.GetVelocity());
    // Use the match rifleman's articulated crawl below crouch height.
    // Blend at the hand-off, before the elbows and knees reach the floor.
    TOptional<Arsenal::FSoldier> crawl;
    const double weight=Ramp(Prone*5.);
    if(weight>UE_SMALL_NUMBER)
    {
        Volga::Play::Man man;
        man.stance=Volga::Play::Prone;
        man.height=FMath::Lerp(Volga::Play::LowHeight,Volga::Play::FlatHeight,Prone);
        man.pitch=FMath::DegreesToRadians(FMath::Clamp(aim.Pitch,-12.,42.));
        man.velocity=Dispatch::Metres(velocity*.01);
        man.grounded=grounded;
        man.aim=p.Zoom;
        man.stride=p.Gait;
        if(p.Range)
        {
            const auto& kit=p.Range->Kit;
            man.lastShot=kit.SinceShot;
            man.load=kit.Load;
            if(kit.Grenade) man.kit=Volga::Play::Bomb;
            man.throwing=kit.Prepared;
            if(kit.Prepared) man.arm=kit.Held;
            man.underhand=kit.Short;
        }
        Dispatch::DressRig(crawl.Emplace(),Volga::Play::Mosin,man);
        const FTransform world(heading,feet);
        for(int i=0;i<Volga::PieceCount;++i)
        {
            auto& part=crawl->Pose[i];
            part.ScaleTranslation(100.);
            part=part*world;
            if(weight==1.) p.Body[i]->SetWorldTransform(part);
        }
        if(weight==1.)
        {
            for(auto& shoe:Sole) shoe.bFixed=false;
            return;
        }
    }
    const auto place=[&](int i,FVector at,FQuat rot,double length=1.)
    {
        FTransform part(heading*rot,position(at),FVector(1.,1.,length));
        if(crawl) part.BlendWith(crawl->Pose[i],weight);
        p.Body[i]->SetWorldTransform(part);
    };
    const auto bone=[&](int i,FVector a,FVector b,double length)
    {
        const FVector axis=b-a;
        place(i,a,FQuat::FindBetweenNormals(-FVector::UpVector,axis.GetSafeNormal()),axis.Size()/length);
    };
    const double v=velocity.Size2D();
    const auto smooth=[&](double a,double b,double rate){return bFirst?b:EaseTo(a,b,rate,dt);};
    Stride=smooth(Stride,grounded?Ramp(v/104.):0.,18.);
    Flight=smooth(Flight,grounded?0.:1.,grounded?22.:13.);
    Lift=smooth(Lift,grounded?0.:FMath::Clamp(velocity.Z/330.,-1.,1.),14.);
    if(v>3.)
    {
        const FVector travel=velocity.GetSafeNormal2D();
        Direction=bFirst?travel:FMath::Lerp(Direction,travel,1.-FMath::Exp(-dt*20.));
    }
    const double phase=p.Gait/(2.*Volga::Pi);
    const double run=p.Carry;
    const double cycle=std::sin(p.Gait);
    const double sway=cycle*Stride;
    const double bounce=std::cos(2.*p.Gait)*Stride;
    const double breath=std::sin(p.Breath*2.35);
    const double duty=.465+.11*Crouch-.157*run;
    const double step=StepLength(p.bIsCrouched,v);
    const double pitch=FMath::Clamp(aim.Pitch,-52.,48.);
    const double focus=p.Zoom*(1.-p.Stow);
    const double lean=p.Tilt;
    const FCollisionQueryParams params(SCENE_QUERY_STAT(MovementFoot),false,&p);
    FVector ankle[2];
    double toe[2],level=0.;
    for(int i=0;i<2;++i)
    {
        const double side=i?1.:-1.;
        const double beat=FMath::Frac(phase+.5*i);
        const bool planted=beat<duty;
        const double swing=planted?0.:(beat-duty)/(1.-duty);
        const double arc=std::sin(swing*Volga::Pi);
        const double reach=planted?(duty-2.*beat):duty*(2.*Ramp(swing)-1.);
        const double height=arc*(10.5+13.*run-3.6*Crouch)*Stride;
        const double lead=1.-Ramp((1.-beat)/.15);
        const double heel=1.-Ramp(beat/.101);
        const double roll=(lead+heel)*12.-arc*(28.+17.*run)*(1.-swing);
        toe[i]=roll*Stride-Flight*(24.-side*13.);
        FVector foot(-side*(6.+7.*Crouch)*(1.-Stride),side*(12.+5.*Crouch),0.);
        foot+=Direction*(reach*step*Stride);
        foot.Y+=side*arc*Stride*(2.5+FMath::Abs(Direction.Y)*9.);
        foot.X+=Flight*(side*21.-8.+Lift*5.);
        // Feet stay anchored while loaded. Release on a turn, a stop or a
        // reversal before the two legs can cross or pull the hip backwards.
        FSole& shoe=Sole[i];
        if(grounded && planted && Stride>.82)
        {
            const FVector target=position(foot);
            if(!shoe.bFixed || FVector::Dist2D(shoe.Contact,target)>8.) shoe.Contact=target;
            shoe.bFixed=true;
            const FVector anchored=heading.UnrotateVector(shoe.Contact-feet);
            foot.X=anchored.X;foot.Y=anchored.Y;
        }
        else shoe.bFixed=false;
        double floor=0.;
        if(grounded)
        {
            const FVector sample=position(foot);
            FHitResult hit;
            if(p.GetWorld()->LineTraceSingleByChannel(hit,sample+FVector(0,0,39.),sample-FVector(0,0,39.),
                ECC_Visibility,params) && hit.ImpactNormal.Z>.7)
                floor=hit.ImpactPoint.Z-feet.Z;
        }
        shoe.Elevation=smooth(shoe.Elevation,floor,35.);
        level+=shoe.Elevation*.5;
        const double turn=FMath::DegreesToRadians(toe[i]);
        foot.Z=shoe.Elevation+8.88+height+Flight*(14.+side*6.)+
            FMath::Max(8.8*std::sin(turn),-18.2*std::sin(turn));
        ankle[i]=foot;
    }
    const double drop=Stride*(2.5+run*3.)+bounce*(2.1+run*2.3);
    FVector pelvis(-3.-6.*Crouch-3.5*run,1.9*sway+3.*lean,
        93.6-39.*Crouch-drop-p.Impact*1.51+level);
    // On slopes, lower the pelvis enough for the downhill foot to reach.
    for(int i=0;i<2;++i)
    {
        const FVector a=pelvis+FVector(0.,i?10.6:-10.6,0.);
        const double horizontal=FVector::DistSquared2D(a,ankle[i]);
        pelvis.Z=FMath::Min(pelvis.Z,ankle[i].Z+FMath::Sqrt(FMath::Max(0.,87.*87.-horizontal)));
    }
    const double jacket=-5.-Crouch*26.-Stride*6.-run*11.+pitch*focus*.22;
    const FQuat chest=FRotator(jacket+.4*breath+.8*bounce,
        8.+focus*11.+(4.+3.*run)*sway,lean*17.-sway*2.8).Quaternion();
    const auto socket=[&](FVector point){return pelvis+chest.RotateVector(point);};
    place(Volga::Tunic,pelvis,chest);
    const FQuat head=FRotator(pitch*.67-2.-run*4.+.26*breath,-.38*sway,lean*6.+focus*8.).Quaternion();
    place(Volga::Helmet,socket({1.5,0.,58.})+FVector(2.5*focus,3.8*focus,-2.6*focus),head);

    // Keep the butt against the shoulder and derive both grips from the
    // same transform as the visible weapon. A lowered rifle frees one arm.
    const double relaxed=1.-focus;
    const double kick=p.Range?p.Range->Kit.Kick():0.;
    const double load=p.Range&&p.Range->Kit.Reloading?1.:0.;
    const FQuat raised=FRotator(-16.*relaxed+pitch*(.23+.77*focus)-run*9.+.9*bounce+kick*4.+load*12.,
        -29.*relaxed-6.*focus-16.*run+2.*sway,lean*8.-run*10.-load*26.).Quaternion();
    const FQuat lowered=FRotator(-29.+sway*8.,6.,-14.).Quaternion();
    const FQuat gun=FQuat::Slerp(raised,lowered,p.Stow);
    const FVector stock=socket({9.-focus,16.-5.*focus,38.+11.*focus-5.*run+.36*breath});
    const FVector grip(7.,2.,-6.);
    const FVector bore=FMath::Lerp(stock+raised.RotateVector({24.,0.,7.6}),
        socket({7.-15.*sway,34.,1.+10.*run})-lowered.RotateVector(grip),p.Stow);
    place(Volga::LongGun,bore,gun);
    for(int i=0;i<2;++i)
    {
        const double side=i?1.:-1.;
        const int n=i*Volga::SideCount;
        const FVector hip=pelvis+FVector(0.,side*10.6,0.);
        const FVector knee=Hinge(hip,ankle[i],{1.,side*(.16+.42*Crouch),0.},44.5,43.);
        bone(n+Volga::Thigh,hip,knee,44.5);
        bone(n+Volga::Shin,knee,ankle[i],43.);
        place(n+Volga::Boot,ankle[i],FRotator(toe[i],side*(7.+Crouch*9.),0.).Quaternion());
        const FVector shoulder=socket({.6,side*21.8,44.2});
        const FVector palm=bore+gun.RotateVector(i?grip:FVector(32.-3.*focus,-1.7,-7.));
        const double loose=i?0.:Ramp((p.Stow-.1)/.66);
        FVector hand=FMath::Lerp(palm,socket({6.+24.*sway,-29.,-10.+11.*run+9.*FMath::Abs(sway)}),loose);
        if(p.Range && p.Range->Kit.Grenade)
        {
            const auto& kit=p.Range->Kit;
            const double prep=kit.Prepared?Ramp(kit.Held*4.):0.,release=1.-Ramp(kit.SinceThrow*2.);
            hand=i?socket({28.-49.*prep+30.*release,31.-9.*release,31.+31.*prep+23.*release}):
                socket({24.+19.*prep,-29.,17.+24.*prep});
        }
        else if(i&&p.Range)
            hand+=gun.RotateVector({-6.*p.Range->Kit.Bolt()+12.*load,2.*load,12.*p.Range->Kit.Bolt()+8.*load});
        const FQuat fist=FQuat::Slerp(gun,FRotator(-72.+25.*sway,0.,22.).Quaternion(),loose);
        const FVector wrist=hand+fist.RotateVector({-4.,side*2.,-2.4});
        const FVector elbow=Hinge(shoulder,wrist,{-.56,side*(.35+focus*.28),-1.},30.5,26.4);
        bone(n+Volga::Sleeve,shoulder,elbow,30.5);
        bone(n+Volga::Forearm,elbow,wrist,26.4);
        place(n+Volga::Hand,hand,fist);
    }
}
