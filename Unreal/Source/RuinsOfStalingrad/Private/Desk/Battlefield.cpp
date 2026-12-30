#include "Desk/FieldScene.h"
#include "Components/AudioComponent.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Arsenal;

void FFieldScene::Display(const Round& state,double dt,bool seeHands)
{
    Remainder+=dt;
    const int steps=FMath::Min(20,FMath::FloorToInt(Remainder/PhysicsStep));
    Remainder-=steps*PhysicsStep;
    for(int i=0;i<Players;++i)
    {
        const auto& p=state.men[i];
        const int team=Team(i),index=Class(i);
        auto& man=Soldiers.Men[i];
        auto& kit=Soldiers.Kits[team];
        if(!p.Alive())
        {
            if(man.Alive())man.Collapse({.18,.15,.0},false);
            const bool WasMoving=man.Moving;
            for(int k=0;k<steps&&man.Moving;++k)
                if(man.StepFall(*Site->ShotSurface))Sound(ECue::Ground,.398f,.837f+i*.041f,&man.Pins[FSoldier::Pack].P);
            if(WasMoving&&!man.Moving)++Settled;
            man.PoseFromPins();
        }
        bool self=i==Slot && (!Site->House || seeHands);
#if WITH_EDITOR
        if(RailFOV>0.f)self=false;
#endif
        man.Visible=!self || !p.Alive();
        for(int n=0;n<PieceCount;++n)
        {
            if(n==LongGun)continue;
            const bool near=self&&(FVector::DistSquared(Eye*.01,man.Pose[n].GetTranslation())<.109 || n<Thigh);
            if(man.Visible&&!near)kit.Mesh[n].Set(index,man.Pose[n]);
            else kit.Mesh[n].Hide(index);
        }
        const int primary=Gun(i,Primary),sidearm=Gun(i,Secondary);
        const bool visible=man.Visible || (self&&!seeHands&&state.phase==Victory);
        const bool pistol=p.kit==Secondary && !p.fastening;
        if(visible&&!pistol)
        {
            FTransform at=man.Pose[LongGun];
            if(p.Alive()&&(p.kit>=Bomb||p.aid>0.||p.fastening||p.Releasing()))
            {
                auto base=man.Pose[Tunic];
                at=FTransform(FRotator(62.,0.,91.),FVector(-.287,-.06,.049))*base;
            }
            Guns[primary].Set(0,at);
        }
        else Guns[primary].Hide(0);
        if(visible&&pistol)Guns[sidearm].Set(index,man.Pose[LongGun]);
        else Guns[sidearm].Hide(index);
        if(visible&&p.kit==Bomb&&p.Alive())
        {
            const auto& grip=man.Pose[Hand+SideCount];
            Held[team].Set(index,FTransform(grip.GetRotation(),grip.TransformPosition({.024,-.032,.021})));
        }
        else Held[team].Hide(index);
    }
    Soldiers.Flush();
    for(auto& held:Held)held.Flush();
    for(auto& gun:Guns)gun.Flush();
}
void FFieldScene::World(const Round& state,double dt)
{
    bool onBack=state.carrier==Slot;
#if WITH_EDITOR
    if(RailFOV>0.f)onBack=false;
#endif
    if(state.refresh>0. || onBack)Satchel.Hide(0);
    else if(state.carrier>=0)
    {
        const auto& man=Soldiers.Men[state.carrier];
        auto base=man.Pose[Tunic];
        Satchel.Set(0,FTransform(FRotator(.0,87.,-4.),FVector(-.291,-.063,.049),FVector(.829))*base);
    }
    else Satchel.Set(0,FTransform(FRotator(.0,state.parcel*29.+23.,.0),Unreal(state.bag)+FVector(.0,.0,.021)));
    Satchel.Flush();
    Danger=0.;
    const auto& mine=state.men[Slot];
    for(int t=0;t<2;++t)
    {
        const auto& team=state.teams[t];
        auto& post=Station[t];
        if(team.wire.Exists())post.Set(0,FTransform(FQuat::Identity,Unreal(team.wire.pos)));
        else post.Hide(0);
        post.Flush();
        const auto& support=team.call;
        if(support.kind==BarrageCall && support.delay>0.)
        {
            double delay=support.delay;
            const FVector at=Unreal(support.target);
            if(delay<2.8 && !Call[t])
            {
                Call[t]=1;
                Sound(ECue::Whistle,.83f,1.02f,&at);
            }
            if(delay<3.9 && (support.target-mine.pos).Sq()<Square(10.47))Danger=1.;
        }
        else Call[t]=0;
    }
    for(int i=0;i<Packets;++i)
    {
        const auto& g=state.charges[i];
        for(int side=0;side<2;++side)
        {
            if(g.time<=0. || Team(g.owner)!=side){Bombs[side].Hide(i);continue;}
            const double age=FragDelay-g.time;
            FVector at=Unreal(g.pos);
            double scale=1.067;
            // Leave the palm before converging with the eye-based collision
            // trace. Never draw a just-released grenade inside the camera.
            if(age<.166 && !g.rest)
            {
                const double release=Smooth(0.,.166,age);
                FVector hand;
                if(g.owner==Slot)
                {
                    const bool shortToss=mine.underhand;
                    hand=Eye*.01+Angle.RotateVector(FVector(.144,.087,shortToss?-.073:-.022));
                    scale=.25+release*.817;
                }
                else hand=Soldiers.Men[g.owner].Pose[Hand+SideCount].GetTranslation();
                at=FMath::Lerp(hand,at,release);
            }
            Bombs[side].Set(i,FTransform(FRotator(g.rest?89.:age*516.,i*103.+(g.rest?0.:age*357.),g.rest?5.:age*138.),
                at,FVector(scale)));
        }
    }
    for(auto& bombs:Bombs)bombs.Flush();
    InCloud=0.;
    for(int j=0;j<Bursts;++j)
    {
        const auto& cloud=state.clouds[j];
        const double age=14.-cloud.time;
        if(cloud.time>0.)
        {
            const double d=(cloud.pos+Up*1.61-mine.Eye()).Length();
            InCloud=FMath::Max(InCloud,Smooth(.01,1.4,cloud.RadiusNow()-d));
        }
        for(int v=0;v<6;++v)
        {
            auto& collection=Smoke[v%2];
            const int n=3*j+v/2;
            if(cloud.time<=0.){collection.Hide(n);continue;}
            const auto a=age*.172+v*2.4+j*1.83;
            const auto r=cloud.RadiusNow();
            const auto c=cloud.pos+Up*(.17+r*(.24+.166*(v%3)))+Direction(a)*r*(v==0?.01:.481);
            const auto radius=r*(.634+.061*std::sin(a*4.+v));
            collection.Set(n,FTransform(FRotator(std::cos(a)*33.,a/Deg,12.*v),Unreal(c),FVector(radius,radius,.841*radius)));
        }
    }
    for(auto& group:Smoke)group.Flush();
    const double outdoor=Smooth(-265.,-32.,Eye.Z);
    Owner->Exposure+=(Site->ExposureAt(Eye)-Owner->Exposure)*(1.-std::exp(-dt*2.48));
    const double shelter=Owner->Exposure;
    const double bed=mine.Alive()?1.:.648;
    if(Owner->Wind)Owner->Wind->SetVolumeMultiplier(float(bed*(.032+outdoor*(.068+.088*shelter))));
    if(Owner->Draft)Owner->Draft->SetVolumeMultiplier(float(.011+(1.-outdoor)*.237));
    if(Owner->RainBed)Owner->RainBed->SetVolumeMultiplier(float(bed*(.013+(.056+.118*shelter)*outdoor)));
    if(Owner->Eaves)Owner->Eaves->SetVolumeMultiplier(float(bed*(.024+(.029+.102*(1.-shelter))*outdoor)));
}
void FFieldScene::Camera(const Round& state,double dt)
{
    const auto& p=state.men[Slot];
    Shake=FMath::Max(.0,Shake-dt*2.34);
    Whitening=FMath::Max(.0,Whitening-dt);
    if(!p.Alive())
    {
        // Keep the point of view attached to this life for ten seconds.
        // The smoothed face direction follows the same physical head that
        // everyone sees, with a small clearance above brick and concrete.
        auto& body=Soldiers.Men[Slot];
        const auto& helmet=body.Pose[Helmet];
        const auto face=helmet.GetRotation();
        const auto head=body.Pins[FSoldier::Crown].P;
        auto target=head+face.RotateVector({.092,.0,-.022});
        if(!Fallen)
        {
            FallEye=Eye.IsNearlyZero()||FVector::Dist(Eye*.01,head)>1.24?head:Eye*.01;
            FallAngle=Angle.Quaternion();
            Fallen=true;
        }
        DropTime+=dt;
        FVector normal;
        for(int k=0;k<3;++k)Site->ShotSurface->PushOut(target,.109,normal);
        const double track=1.-std::exp(-dt*(body.Moving?18.:8.6));
        FallEye=FMath::Lerp(FallEye,target,track);
        Site->ShotSurface->PushOut(FallEye,.079,normal);
        FallAngle=FQuat::Slerp(FallAngle,face,1.-std::exp(-dt*(body.Moving?5.8:4.3))).GetNormalized();
        Eye=FallEye*100.;
        Angle=FallAngle.Rotator();
        // Let the fall finish before easing the gaze just clear of the
        // ground. Keep the physical direction and roll of the head.
        Angle.Pitch+=FMath::Max(0.,-9.-Angle.Pitch)*Smooth(.64,1.46,DropTime);
        FieldOfView=89.f;
        return;
    }
    const auto aim=Sight(p,Slot,state.tick);
    const double dtSmooth=1.-std::exp(-dt*21.);
    if(p.grounded && !p.Climbing())
    {
        if(Vertical< -2.9)Shake=FMath::Max(Shake,Clamp(-Vertical*.053,.0,.61));
        if(Planted&&FMath::Abs(Floor-p.pos.z)<.51)Floor+=(p.pos.z-Floor)*dtSmooth;
        else Floor=p.pos.z;
    }
    else Floor=p.pos.z;
    Planted=p.grounded;
    Vertical=p.velocity.z;
    const double pace=Clamp(std::sqrt(p.velocity.FlatSq())/2.77)*(p.grounded?1.:0.);
    const double movement=.337*(1.-p.aim)*pace*MotionScale;
    const double tremor=Shake*.697*MotionScale;
    const double bob=movement*std::sin(2.*p.stride);
    const double lift=movement*(.036*std::cos(2.*p.stride)+.009*std::sin(p.stride));
    Eye=Unreal(p.Eye()+Up*(Floor-p.pos.z+lift))*100.;
    Angle={aim.pitch/Deg+.31*bob+tremor*std::sin(Time*89.),aim.yaw/Deg+tremor*std::cos(Time*101.),
        p.lean*p.leanRoom*5.34+movement*std::sin(p.stride)+1.33*tremor*std::sin(Time*63.)};
    NowAimed=Smooth(0.,1.,p.aim);
    FieldOfView=float(92.-NowAimed*(p.kit==Secondary?20.:Class(Slot)==Play::Rifle?32.:26.)+Hands.Run*2.44);
}
}
