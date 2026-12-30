#include "Combat/Range.h"
#include "Art/Works.h"
#include "RuinsMode.h"
#include "MovementStudy.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace Arsenal
{
using namespace Volga;
void FRange::Gear()
{
    const auto prop=[&](const Mesh& part)
    {
        auto* item=Site->MakePiece(*Site,part);
        item->SetOnlyOwnerSee(false);
        item->SetCastShadow(false);
        return item;
    };
    Slider=prop(Bolt());
    Strip=prop(Clip());
    Held=prop(Grenade(true));
    Arm=prop(ThrowingHand());
    ThirdBomb=prop(Grenade(true));
    Grenades.Init(*Site,Grenade(),Site->Paint,UE_ARRAY_COUNT(Bombs),true);
    const TCHAR* files[]={TEXT("S_mosin1"),TEXT("S_mosin2"),TEXT("S_mosin3"),TEXT("S_fragment"),
        TEXT("S_cycle"),TEXT("S_feed"),TEXT("S_ringpin"),TEXT("S_knock"),TEXT("S_strike"),TEXT("S_fall"),
        TEXT("S_brick"),TEXT("S_iron")};
    static_assert(UE_ARRAY_COUNT(files)==SoundCount);
    Player->RangeAudio.Reset();
    for(const auto* file:files)
    {
        const auto path=FString::Printf(TEXT("/Game/Ruins/%s.%s"),file,file);
        Player->RangeAudio.Add(LoadObject<USoundBase>(nullptr,*path));
    }
    Player->ImpactAudio=NewObject<USoundAttenuation>(Player);
    auto& a=Player->ImpactAudio->Attenuation;
    a.bAttenuate=true;
    a.bSpatialize=true;
    a.AttenuationShapeExtents=FVector(470.,0.,0.);
    a.FalloffDistance=4200.f;
    a.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
}
void FRange::Sound(ESample sample,float volume,float pitch,const FVector* at)
{
    USoundBase* wave=Player->RangeAudio[sample];
    if(!wave) return;
    if(at) UGameplayStatics::PlaySoundAtLocation(Player,wave,*at*100.,volume,pitch,0.f,Player->ImpactAudio);
    else UGameplayStatics::PlaySound2D(Player,wave,volume,pitch);
}
void FRange::Message(const FString& message,double duration)
{
    Notice=message;
    Toast=duration;
    Player->Intro=0.f;
}
void FRange::Cancel()
{
    Trigger=Released=Next=TopOff=Short=CancelHold=false;
    Kit.Prepared=false;
    Kit.Held=0.;
    Arc.Reset();
}
void FRange::Input(APlayerController& pc,bool running)
{
    const auto tap=[&](const FKey& key){return pc.WasInputKeyJustPressed(key);};
    Next=tap(EKeys::G);
    TopOff=tap(EKeys::R);
    const bool left=tap(EKeys::LeftMouseButton);
    const bool right=tap(EKeys::RightMouseButton);
    Short=Kit.Grenade&&right&&!left;
    Trigger=left||Short;
    // Keep the selected throw even if the player presses a second button.
    const FKey hold=(Kit.Prepared?Kit.Short:Short)?EKeys::RightMouseButton:EKeys::LeftMouseButton;
    Released=(Kit.Prepared||Trigger)&&!pc.IsInputKeyDown(hold);
    CancelHold=running||(!Player->bDisplayRifle && !Trigger);
    if(Next||TopOff||Trigger)
    {
        Player->bInspect=false;
        Player->bDisplayRifle=true;
    }
    if(running) Trigger=false;
}
FContact FRange::FirstContact(FVector p,FVector dir,double distance) const
{
    FContact hit{distance};
    Site->ShotSurface->Trace(p,dir,hit);
    Company.Trace(p,dir,hit);
    return hit;
}
void FRange::Wet(int index,int part,FVector p,FVector dir,FVector n,double intensity)
{
    Fx.Spatter(Company.Men[index],index,part,p,dir,n,intensity);
    Sound(Strike,.44f,.924f+float(index%6)*.029f,&p);
}
void FRange::Impact(FVector p,FVector dir,const FContact& hit)
{
    if(hit.Target>=0)
    {
        auto& person=Company.Men[hit.Target];
        const auto area=Region(hit.Part);
        const bool alive=person.Alive();
        Wet(hit.Target,hit.Part,p,dir,hit.Normal,area==EWound::Head?1.26:area==EWound::Chest?1.11:.89);
        person.Strike(hit.Part,p,dir);
        if(alive && !person.Alive()) ++Down;
        const TCHAR* label=area==EWound::Head?TEXT("HEAD"):area==EWound::Chest?TEXT("TORSO"):
            area==EWound::Arm?TEXT("ARM"):TEXT("LEG");
        Result=FString::Printf(TEXT("%s    %s    %.1f m"),label,
            !alive?TEXT("FALLEN"):person.Alive()?TEXT("WOUNDED"):TEXT("DOWN"),hit.Distance);
        ReportTime=2.24;
        return;
    }
    const int r=int(hit.Colour>>16)&255,g=int(hit.Colour>>8)&255,b=int(hit.Colour&255);
    const bool metal=(b>=r&&g>=r)||(g>r*1.1)||(r>142&&g>b*1.36&&g>r*.7&&b<86);
    Fx.SurfaceStrike(p,hit.Normal,metal);
    Sound(metal?IronHit:BrickHit,metal?.22f:.33f,1.f+(Fired%4-2)*.036f,&p);
    Result=FString::Printf(TEXT("%s    %.1f m"),metal?TEXT("METAL"):TEXT("SURFACE"),hit.Distance);
    ReportTime=1.44;
}

bool FRange::Shoot()
{
    if(!Kit.Fire())
    {
        if(!Kit.Grenade && Kit.Rounds==0 && !Kit.Reloading) Message(TEXT("R   Reload"));
        return false;
    }
    const FVector eye=Player->Eye*.01,dir=Player->Look.Vector();
    const auto hit=FirstContact(eye,dir,150.);
    const FVector end=eye+dir*hit.Distance;
    if(hit.Distance<150.) Impact(end,dir,hit);
    // Only a nearby unobstructed miss makes someone duck. No alert or
    // remembered shooter position propagates to soldiers behind walls.
    for(int i=0;i<Population;++i)
    {
        auto& person=Company.Men[i];
        if(!person.Alive()||!person.Visible||hit.Target==i) continue;
        const auto& head=person.Pins[FSoldier::Crown].P;
        const FVector near=eye+dir*FMath::Clamp((head-eye)|dir,0.,hit.Distance);
        if((head-near).SizeSquared()<1.24 && Site->ShotSurface->Clear(near-dir*.03,head))
            person.Alarm=1.12;
    }
    const auto right=Player->Look.RotateVector(FVector::RightVector);
    FVector muzzle=eye+dir*.985+right*(.07*(1.-Player->Zoom))-FVector(0.,0.,.035+.158*(1.-Player->Zoom));
    if(Player->bThirdPerson && Player->Study->bExterior)
        muzzle=Player->Body[LongGun]->GetComponentTransform().TransformPosition({106.,0.,0.})*.01;
    if(!Site->ShotSurface->Clear(eye,muzzle)) muzzle=eye+dir*FMath::Max(.01,hit.Distance*.5);
    Fx.Muzzle(muzzle,dir);
    Sound(ESample(int(ReportA)+(Fired%3)),.604f,.978f+.006f*(Fired%7));
    ++Fired;
    Player->Intro=0.;
    return true;
}
void FRange::Eject()
{
    const FVector right=Player->Look.RotateVector(FVector::RightVector);
    Fx.Eject(Player->Eye*.01+Player->Look.RotateVector({.42,.065,-.061}),
        right*(1.64+.07*(Fired%4))+FVector(0.,0.,1.865)+Player->GetVelocity()*.01);
}

void FRange::Weapon(double dt)
{
    const double previous=Kit.SinceShot;
    Kit.Advance(dt);
    if(!Kit.Grenade && !Kit.Reloading)
    {
        if(previous<.305&&Kit.SinceShot>=.305) Sound(Cycle,.35f);
        if(previous<.467&&Kit.SinceShot>=.467) Eject();
    }
    if(Next)
    {
        if(Kit.Select()) Message(Kit.Grenade?TEXT("LMB   Throw     RMB   Toss short"):TEXT("Mosin    /    Five rounds per clip"),2.2);
    }
    else if(CancelHold) Cancel();
    else if(TopOff && Kit.Reload()) Sound(Feed,.38f,.967f);
    else if(Kit.Grenade)
    {
        if(Trigger) StartThrow(Short);
        if(Released) Throw();
    }
    else if(Trigger && !Player->bJog) Shoot();
    if(Kit.Prepared) DrawArc();
    else Arc.Reset();
    Trigger=Short=Next=Released=TopOff=CancelHold=false;
    const double kick=Kit.Kick();
    Player->Look.Pitch+=kick*2.18+Shake*.85*std::cos(Kit.SinceThrow*84.);
    Player->Look.Yaw+=kick*(Fired%2?.29:-.45)+Shake*.48*std::sin(Kit.SinceThrow*56.);
    Player->Look.Roll+=Shake*1.32*std::cos(Kit.SinceThrow*75.);
    Shake*=FMath::Exp(-dt*8.9);
    if(Player->bThirdPerson)
    {
        const auto eye=Player->Eye*.01,dir=Player->Look.Vector();
        Sight=(eye+dir*FirstContact(eye,dir,75.).Distance)*100.;
    }
}
}
