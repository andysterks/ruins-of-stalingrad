#include "RuinsMode.h"
#include "Art/Works.h"
#include "Review.h"
#include "MovementStudy.h"
#include "Combat/Range.h"
#include "Desk/DispatchGame.h"
#include "Desk/HouseSite.h"
#include "Desk/DispatchTest.h"

#include "Camera/CameraTypes.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float CrouchHalfHeight=57.f;
constexpr float ProneHalfHeight=32.f;
USoundBase* FindSound(const TCHAR* name)
{
    return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Ruins/%s.%s"),name,name));
}
}
ARuinsWalker::ARuinsWalker()
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=true;
    bUseControllerRotationPitch=false;
    bUseControllerRotationRoll=false;
    SpawnCollisionHandlingMethod=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    GetCapsuleComponent()->InitCapsuleSize(32.f,89.f);
    auto* move=GetCharacterMovement();
    move->GetNavAgentPropertiesRef().bCanCrouch=true;
    move->SetCrouchedHalfHeight(CrouchHalfHeight);
    move->MaxWalkSpeed=275.f;
    move->MaxWalkSpeedCrouched=129.f;
    move->MaxAcceleration=1130.f;
    move->BrakingDecelerationWalking=1190.f;
    move->GroundFriction=5.4f;
    move->MaxStepHeight=33.f;
    move->SetWalkableFloorAngle(43.f);
    move->AirControl=.19f;
    move->GravityScale=1.19f;
    move->JumpZVelocity=335.f;
    move->bMaintainHorizontalGroundVelocity=true;
    move->bCanWalkOffLedgesWhenCrouching=true;
    move->bUseFlatBaseForFloorChecks=false;
    JumpMaxCount=1;
    JumpMaxHoldTime=0.f;
    BaseEyeHeight=74.f;
    CrouchedEyeHeight=42.f;
}

void ARuinsWalker::BeginPlay()
{
    Super::BeginPlay();
    // The engine ignores -FPS in Shipping. Only honor the requested sample
    // rate in unattended offscreen tests that ask for a fixed clock.
    if(FApp::IsUnattended() && FApp::UseFixedTimeStep() && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        int rate=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("FPS="),rate) && rate>=30 && rate<=240)
            FApp::SetFixedDeltaTime(1./rate);
    }
    for (TActorIterator<AWorksSite> it(GetWorld());it;++it) { Site=*it; break; }
    if(Site) Rifle=Site->MakeRifle(*this);
    FeetSounds[0]=FindSound(TEXT("S_step1")); FeetSounds[1]=FindSound(TEXT("S_step2")); FeetSounds[2]=FindSound(TEXT("S_step3"));
    Vault=FindSound(TEXT("S_vault"));
    for(int i=0;i<3;++i)
    {
        Paving[i]=FindSound(*FString::Printf(TEXT("S_floor%d"),i+1));
        MetalSteps[i]=FindSound(*FString::Printf(TEXT("S_steel%d"),i+1));
    }
    WindSound=FindSound(TEXT("S_air"));
    if(!WindSound) WindSound=FindSound(TEXT("S_wind"));
    if(WindSound) Wind=UGameplayStatics::SpawnSound2D(this,WindSound,.28f,1.f);
    if(auto* sound=FindSound(TEXT("S_draft"))) Draft=UGameplayStatics::SpawnSound2D(this,sound,.009f,1.f);
    if(auto* sound=FindSound(TEXT("S_drizzle"))) RainBed=UGameplayStatics::SpawnSound2D(this,sound,.185f,1.f);
    if(auto* sound=FindSound(TEXT("S_roof"))) Eaves=UGameplayStatics::SpawnSound2D(this,sound,.04f,1.f);
    if(FParse::Param(FCommandLine::Get(),TEXT("WorksReview")) || FParse::Param(FCommandLine::Get(),TEXT("WorksFilm"))
       || FParse::Param(FCommandLine::Get(),TEXT("WorksViews"))
       || FParse::Param(FCommandLine::Get(),TEXT("WorksWalk"))) Review=MakeShared<FSiteReview>();
    if(Site && !Review) Game=MakeShared<Dispatch::FGame>(*this);
    if(Site && Review && !Review->bViews)
    {
        Range=MakeShared<Arsenal::FRange>();
        Range->Init(*this,Review?194210u:FPlatformTime::Cycles());
    }
}
void ARuinsWalker::EndPlay(const EEndPlayReason::Type reason)
{
    if(Game)Game->Stop();
    Game.Reset();
    Super::EndPlay(reason);
}
void ARuinsWalker::ChangeSite(int32 district,bool playing,bool renew,bool twinHouses)
{
    if(!renew && Site && Site->DistrictId==district && playing==Site->Land.IsValid() && twinHouses==Site->House.IsValid())return;
    if(Site)
    {
        Site->House.Reset(); // Cancel any in-flight assembly before leaving the district.
        Site->Destroy();
    }
    Site=GetWorld()->SpawnActor<AWorksSite>();
    if(twinHouses)Site->House=MakeShared<Dispatch::FHouseSite>();
    Site->ConstructSite(district,playing);
}
FVector ARuinsWalker::Feet() const
{
    return GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
const char* ARuinsWalker::LocationName() const
{
    const FVector p=Eye*.01;
    return Volga::Zone({p.X,p.Y,p.Z});
}
void ARuinsWalker::MoveToFeet(FVector point,FRotator aim)
{
    if(Range) Range->Cancel();
    auto* move=GetCharacterMovement();
    move->StopMovementImmediately();
    bCrouchToggle=bProneToggle=bSprintInterrupted=false;
    bInspect=false;
    UnCrouch();
    SetActorLocationAndRotation(point+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.25),
        FRotator(0.,aim.Yaw,0.),false,nullptr,ETeleportType::TeleportPhysics);
    if(Controller) Controller->SetControlRotation(aim);
    move->SetMovementMode(MOVE_Walking);
    bJog=bLow=bMoving=false;
    YawInertia=PitchInertia=Focus=Impact=Carry=Lean=Tilt=FloorLag=Speed=Gait=0.;
    EyeHeight=163.;
    PrevFloor=Feet().Z;
    if(Study) Study->ResetPose();
    Eye=Feet()+FVector(0.,0.,EyeHeight);
    Look=aim;
    LastZone=UTF8_TO_TCHAR(LocationName());
    AreaNotice=2.7f;
}
void ARuinsWalker::Place(int32 index)
{
    Selected=FMath::Clamp(index,0,int32(UE_ARRAY_COUNT(Volga::Stops))-1);
    const auto& s=Volga::Stops[Selected];
    MoveToFeet(FVector(s.feet.x,s.feet.y,s.feet.z)*100.,FRotator(s.pitch,s.yaw,0.));
    if(Selected==6)
    {
        bInspect=true;
        Stow=1.;
        bFigures=true;
        if(Range) Range->ShowPair(true);
    }
    bMap=false;
    SetMenu(false);
}
void ARuinsWalker::SetMenu(bool open)
{
    bMenu=open;
    if(auto* pc=Cast<APlayerController>(Controller))
    {
        if(bMenu || bMap)
        {
            pc->SetShowMouseCursor(true);
            pc->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
                .SetHideCursorDuringCapture(false));
            GetCharacterMovement()->StopMovementImmediately();
        }
        else
        {
            pc->SetShowMouseCursor(false);
            pc->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        }
    }
}
// A stance toggle wins over the current Shift press. Keep that decision
// through subsequent frames and simulation ticks until Shift is released.
bool ARuinsWalker::SprintRequested(bool shift,bool stanceTap,bool holdCrouch)
{
    bSprintInterrupted=shift && (stanceTap || bSprintInterrupted);
    return shift && !bSprintInterrupted && !holdCrouch;
}

bool ARuinsWalker::IsProne() const
{
    return bIsCrouched && GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()<=ProneHalfHeight+.1f;
}

void ARuinsWalker::Walk(float forward,float right,bool hurry,bool duck,bool leap)
{
    auto* move=GetCharacterMovement();
    bLow=duck && !hurry;
    if(bLow)
    {
        const float half=bProneToggle?ProneHalfHeight:CrouchHalfHeight;
        if(move->GetCrouchedHalfHeight()!=half) move->SetCrouchedHalfHeight(half);
        Crouch();
        // UE normally only tries to crouch when standing. Retry a change
        // in low stance until the larger capsule actually fits overhead.
        if(bIsCrouched && GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()!=half)
            move->Crouch(false);
    }
    else UnCrouch();
    bJog=hurry && forward>.05f && !bLow && !bIsCrouched;
    move->MaxWalkSpeed=bJog?441.f:(forward<-.01f?218.f:279.f)*(1.f-Zoom*.409f);
    move->MaxWalkSpeedCrouched=IsProne()?81.1f*(1.f-.432f*Zoom):127.f-Zoom*26.f;
    const FVector d=FRotator(0,GetControlRotation().Yaw,0).Vector();
    const FVector offset=d*forward+FVector(-d.Y,d.X,0.)*(right*.90f);
    AddMovementInput(offset.GetSafeNormal(),FMath::Min(float(offset.Size()),1.f));
    if(leap && !bLow && move->IsMovingOnGround())
    {
        Jump();
        if(Vault) UGameplayStatics::PlaySound2D(this,Vault,.24f,.97f);
    }
    else StopJumping();
}
void ARuinsWalker::HandleKeys(APlayerController& pc,float dt)
{
    const auto tap=[&](const FKey& k){return pc.WasInputKeyJustPressed(k);};
    const auto held=[&](const FKey& k){return pc.IsInputKeyDown(k);};
    const auto axis=[&](const FKey& a,const FKey& b){return float(held(a))-float(held(b));};
    if(tap(EKeys::Escape)||tap(EKeys::F1))
    {
        if(bMap) { bMap=false; SetMenu(false); }
        else SetMenu(!bMenu);
        Intro=0.f;
        return;
    }
    if(tap(EKeys::M) || tap(EKeys::Tab))
    {
        bMap=!bMap;
        SetMenu(false);
        Intro=0.f;
        return;
    }
    if (tap(EKeys::F3)) bShowFPS=!bShowFPS;
    if (tap(EKeys::H)) { bClean=!bClean; Intro=0.f; }
    if (tap(EKeys::P))
    {
        bFigures=!bFigures;
        if(Range) Range->ShowPair(bFigures);
    }
    if (tap(EKeys::V))
    {
        bDisplayRifle=bInspect || !bDisplayRifle;
        bInspect=false;
    }
    if (tap(EKeys::Equals)||tap(EKeys::Add)) Sensitivity=FMath::Min(.26f,Sensitivity+.01f);
    if (tap(EKeys::Hyphen)||tap(EKeys::Subtract)) Sensitivity=FMath::Max(.025f,Sensitivity-.01f);
    const FKey keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
    for(int32 i=0;i<int32(UE_ARRAY_COUNT(keys));++i)
        if(tap(keys[i])) { Place(i);Intro=0.f;return; }
    if(bMenu||bMap)
    {
        if(bMenu && tap(EKeys::Q)) UKismetSystemLibrary::QuitGame(this,&pc,EQuitPreference::Quit,false);
        if(tap(EKeys::Enter)) { bMap=false; SetMenu(false); }
        return;
    }
    if(tap(EKeys::T)) SetThirdPerson(!bThirdPerson);
    if(Range && (tap(EKeys::F5)||tap(EKeys::F6))) Range->Reset(tap(EKeys::F6));
    const bool hold=held(EKeys::LeftControl)||held(EKeys::RightControl);
    const bool crouch=tap(EKeys::C),prone=tap(EKeys::Z),space=tap(EKeys::SpaceBar);
    const bool sprint=SprintRequested(held(EKeys::LeftShift)||held(EKeys::RightShift),crouch||prone,hold);
    if(prone){bProneToggle=!bProneToggle;bCrouchToggle=false;}
    if(crouch){bCrouchToggle=!bCrouchToggle||bProneToggle;bProneToggle=false;}
    const bool rise=space && bIsCrouched;
    if(sprint || rise) bCrouchToggle=bProneToggle=false;
    const bool duck=bCrouchToggle||bProneToggle||hold;
    const float f=axis(EKeys::W,EKeys::S),r=axis(EKeys::D,EKeys::A);
    if(Range) Range->Input(pc,sprint&&f>0.f);
    Focus=(held(EKeys::RightMouseButton)&&!(sprint&&f>0.f)&&(!Range || (!Range->Kit.Grenade&&!Range->Kit.Reloading)))?1.:0.;
    if(Focus>0.) bInspect=false;
    Lean=(sprint||bProneToggle||IsProne())?0.:axis(EKeys::E,EKeys::Q);
    double x=0.,y=0.;
    pc.GetInputMouseDelta(x,y);
    if(bThirdPerson)
    {
        if(tap(EKeys::MiddleMouseButton)) Study->Recenter();
        if(tap(EKeys::MouseScrollUp)||tap(EKeys::MouseScrollDown))
            Study->Distance=FMath::Clamp(Study->Distance+(tap(EKeys::MouseScrollUp)?-30.:30.),155.,540.);
        if(held(EKeys::LeftAlt)||held(EKeys::RightAlt))
        {
            Study->OrbitYaw=FRotator::NormalizeAxis(Study->OrbitYaw+x*Sensitivity*2.+axis(EKeys::Right,EKeys::Left)*dt*105.);
            Study->OrbitPitch=FMath::Clamp(Study->OrbitPitch+y*Sensitivity*1.55+axis(EKeys::Up,EKeys::Down)*dt*70.,-52.,34.);
            Walk(f,r,sprint,duck,space&&!rise);
            return;
        }
    }
    FRotator aim=pc.GetControlRotation();
    const double yaw=x*Sensitivity*(1.-Zoom*.43)+axis(EKeys::Right,EKeys::Left)*dt*88.;
    const double pitch=y*Sensitivity*(1.-Zoom*.43)+axis(EKeys::Up,EKeys::Down)*dt*70.;
    aim.Yaw=FRotator::NormalizeAxis(aim.Yaw+yaw);
    aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(aim.Pitch)+pitch,-84.,84.);
    aim.Roll=0.;
    pc.SetControlRotation(aim);
    YawInertia=FMath::Clamp(YawInertia-yaw*.15,-2.,2.);
    PitchInertia=FMath::Clamp(PitchInertia-pitch*.15,-2.,2.);
    Walk(f,r,sprint,duck,space&&!rise);
}

void ARuinsWalker::Step(float volume)
{
    const auto p=Feet();
    const bool high=p.Z>16. && p.X>-24., below=p.Z<-26. && p.X<-1650.;
    const bool yard=p.X<-799. && !below;
    const int sample=(Footstep+(Footstep/5))%3;
    USoundBase* sound=high?MetalSteps[sample]:(yard?FeetSounds[sample]:Paving[sample]);
    const float pitch=(high?.96f:(below?.88f:1.f))*(1.f+(Footstep%5-2)*.023f);
    if(sound) UGameplayStatics::PlaySound2D(this,sound,volume*(high?.79f:(yard?.58f:1.32f)),pitch);
    if(below && sound) UGameplayStatics::PlaySound2D(this,sound,volume*.16f,pitch*.84f,.0f);
    ++Footstep;
}
void ARuinsWalker::Landed(const FHitResult& hit)
{
    const float speed=float(-GetVelocity().Z);
    if(speed>183.f)
    {
        Impact=FMath::Min(7.2,speed*.009);
        Step(FMath::Clamp(speed*.0012f,.32f,.79f));
    }
    Super::Landed(hit);
}

void ARuinsWalker::UpdatePose(float dt)
{
    const auto blend=[dt](double a,double b,double rate){return a+(b-a)*(1.-FMath::Exp(-dt*rate));};
    const auto grounded=GetCharacterMovement()->IsMovingOnGround();
    const double v=GetVelocity().Size2D();
    bMoving=v>15.;
    Speed=blend(Speed,grounded?FMath::Clamp(v/280.,0.,1.35):0.,10.);
    const double last=Gait;
    const bool prone=IsProne();
    Gait+=grounded?v*dt*Volga::Pi/(prone?45.3:FMovementStudy::StepLength(bIsCrouched,v)):0.;
    if(grounded && int(last/Volga::Pi)!=int(Gait/Volga::Pi) && v>24.) Step(prone?.075f:bIsCrouched?.16f:bJog?.51f:.32f);
    Breath+=dt;
    Tilt=blend(Tilt,Lean,10.);
    Carry=blend(Carry,bJog&&v>270.?1.:0.,8.5);
    // Jumping to the two figures clears the view for comparison. Walk
    // away and the player's previous stow preference takes effect again.
    if(bInspect && FCStringAnsi::Strcmp(LocationName(),Volga::Stops[6].name)!=0) bInspect=false;
    Stow=blend(Stow,bDisplayRifle&&!bInspect?0.:1.,12.);
    Zoom=float(blend(Zoom,Focus,14.));
    Impact=blend(Impact,0.,11.);
    PitchInertia=blend(PitchInertia,0.,10.);
    YawInertia=blend(YawInertia,0.,10.);
    const double targetEye=prone?Volga::Play::FlatEye*100.:bIsCrouched?99.:163.;
    EyeHeight+=FMath::Clamp(blend(EyeHeight,targetEye,13.8)-EyeHeight,-366.*dt,318.*dt);
    const FVector feet=Feet();
    const double change=feet.Z-PrevFloor;
    if(grounded && bBase && FMath::Abs(change)>5.) FloorLag=FMath::Clamp(FloorLag-change,-21.,21.);
    FloorLag=blend(FloorLag,0.,14.);
    PrevFloor=feet.Z;
    bBase=grounded;
    Look=GetControlRotation();
    const FVector side=FRotator(0.,Look.Yaw,0.).RotateVector(FVector::RightVector);
    const double bob=Speed*(1.-Zoom*.67), step=std::sin(Gait);
    const FVector neutral=feet+FVector(0.,0.,EyeHeight+FloorLag-Impact+.96*bob*std::sin(2*Gait)+.128*std::sin(2.35*Breath));
    FVector offset=side*(Tilt*25.+step*.88*bob)-FVector(0.,0.,4.*FMath::Abs(Tilt));
    if(FMath::Abs(Tilt)>.03)
    {
        FHitResult hit;
        const FCollisionQueryParams params(SCENE_QUERY_STAT(Lean),false,this);
        if(GetWorld()->SweepSingleByChannel(hit,neutral,neutral+offset,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(9.f),params))
            offset*=hit.Time;
    }
    Eye=neutral+offset;
    Look.Roll=4.95*Tilt+.29*bob*step;
    Look.Pitch+=.1*bob*std::sin(2*Gait)-Impact*.22;
    if(Range) Range->Update(dt);
    if(bThirdPerson) Study->Update(*this,dt);
    if(Rifle)
    {
        const double rest=1.-Zoom;
        const FVector hand(0.,.224*rest+.0052*step*bob*rest,
            -(.156*rest+.0359*Zoom+.142*Carry+.48*Stow)+.004*std::sin(2*Gait+.5)*bob*rest+.0016*std::cos(2.35*Breath)*rest);
        const FRotator angle(-2.*rest-14.*Carry-27.*Stow+PitchInertia*rest,
            -9.*rest-13.*Carry+YawInertia*rest+.7*step*rest*bob,-14.*Carry);
        // Keep the tabletop-scale viewmodel inside the player's capsule.
        // Uniform scaling about the eye preserves its apparent size and parallax.
        constexpr double scale=.224;
        Rifle->SetWorldTransform(FTransform(Look.Quaternion()*angle.Quaternion(),
            Eye+Look.RotateVector(hand)*(scale*100.),FVector(scale)));
        if(Range) Range->View(dt);
        else Rifle->SetHiddenInGame(Stow>.975 || bMap || bMenu || (bThirdPerson && Study->bExterior));
    }
    const double outdoor=Volga::Smooth(-269.,-34.,feet.Z);
    const double yard=Volga::Smooth(-595.,-1138.,feet.X);
    Exposure=blend(Exposure,Site?Site->ExposureAt(Eye):0.,2.34);
    if(Wind) Wind->SetVolumeMultiplier(float(.031+(.093+.083*yard)*outdoor));
    if(Draft) Draft->SetVolumeMultiplier(float(.018+(1.-outdoor)*.27));
    if(RainBed) RainBed->SetVolumeMultiplier(float(.012+(.057+.117*Exposure)*outdoor));
    if(Eaves) Eaves->SetVolumeMultiplier(float(.023+(.028+.102*(1.-Exposure))*outdoor));
    const FString name=UTF8_TO_TCHAR(LocationName());
    if(LastZone!=name) { AreaNotice=2.06f;LastZone=name; }
    Intro=FMath::Max(0.f,Intro-dt);
    AreaNotice=FMath::Max(0.f,AreaNotice-dt);
    InspectionHint=FMath::Max(0.f,InspectionHint-dt);
}
void ARuinsWalker::Tick(float dt)
{
    Super::Tick(dt);
    APlayerController* pc=Cast<APlayerController>(Controller);
    if(!pc || !pc->IsLocalController()) return;
    if(!bStarted)
    {
        bStarted=true;
        if(Game) Game->Begin();
        else Place(0);
        if(Review) bClean=true;
    }
    FrameMs=FMath::FInterpTo(FrameMs,dt*1000.f,dt,3.4f);
    if(Game)
    {
        if(!Game->OnRange())
        {
            Game->Frame(*pc,dt);
            return;
        }
        if(Game->Survey)Game->Survey->Advance();
        if((bMenu && pc->WasInputKeyJustPressed(EKeys::Q)) || Game->Click.Action==Dispatch::EAction::Return)
        {
            Game->LeaveRange();
            return;
        }
    }
    if(Review) Review->Advance(*this,dt);
    else HandleKeys(*pc,dt);
    if(Review && Review->bViews) return;
    if(Feet().Z<-870.) Place(Selected);
    UpdatePose(dt);
}
void ARuinsWalker::CalcCamera(float dt,FMinimalViewInfo& lens)
{
    if(!bStarted) { Super::CalcCamera(dt,lens); return; }
    lens.Location=Eye;lens.Rotation=Look;
    lens.AspectRatioAxisConstraint=EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV;
    lens.FOV=lens.DesiredFOV=92.f-Zoom*29.f;
    if(Game && !Game->OnRange())lens.FOV=lens.DesiredFOV=Game->FOV;
    if(bThirdPerson && Study->bExterior)
    {
        lens.Location=Study->Camera;
        lens.Rotation=Study->Angle;
        lens.FOV=lens.DesiredFOV=Study->FOV;
    }
    lens.bConstrainAspectRatio=false;
    lens.PostProcessBlendWeight=1.f;
    auto& pp=lens.PostProcessSettings;
    pp.bOverride_AutoExposureMethod=true;
    pp.AutoExposureMethod=AEM_Manual;
    pp.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    pp.AutoExposureApplyPhysicalCameraExposure=false;
    pp.bOverride_AutoExposureBias=true;pp.AutoExposureBias=-.19f;
    pp.bOverride_VignetteIntensity=true;pp.VignetteIntensity=.31f;
    pp.bOverride_BloomIntensity=true;pp.BloomIntensity=.195f;
    pp.bOverride_ColorSaturation=true;pp.ColorSaturation=FVector4(1.,1.,1.,.84);
    pp.bOverride_AmbientOcclusionIntensity=true;pp.AmbientOcclusionIntensity=.78f;
}
