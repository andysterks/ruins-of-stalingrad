#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Character.h"
#include "RuinsMode.generated.h"

class UProceduralMeshComponent;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class UFont;
struct FSiteReview;
struct FWorksWeather;
struct FPreparedArena;
struct FMovementStudy;
namespace Volga { struct Mesh; }
namespace Volga::Play { struct Arena; }
namespace Arsenal { class FSurface; class FRange; }
namespace Dispatch { class FGame; class FFieldScene; struct FHouseSite; }

UCLASS()
class ARuinsMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARuinsMode();
    virtual void StartPlay() override;
};

UCLASS()
class AWorksSite : public AActor
{
    GENERATED_BODY()
public:
    AWorksSite();
    virtual void Tick(float DeltaSeconds) override;
    void ConstructSite(int32 District=0,bool Playing=false);
    TSharedPtr<Volga::Play::Arena> Land;
    TSharedPtr<Dispatch::FHouseSite> House;
    UProceduralMeshComponent* MakeSection(const Volga::Mesh& Geometry,UMaterialInterface* Surface,bool Shadows=true);
    TSharedPtr<FPreparedArena> Preparing;
    bool EnterDistrict();
    int32 DistrictId=0;
    void ShowFigures(bool show);
    double ExposureAt(FVector point) const;
    UProceduralMeshComponent* MakeRifle(AActor& owner);
    UProceduralMeshComponent* MakePiece(AActor& owner,const Volga::Mesh& part);
    TSharedPtr<Arsenal::FSurface> ShotSurface;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TObjectPtr<UMaterialInterface> Hot;
    UPROPERTY() TObjectPtr<UMaterialInterface> Soot;
    int32 SurfaceCount=0, SolidCount=0, Batches=0;
    double BuildMs=0.;
private:
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Figures;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Hook;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Smoke;
    TSharedPtr<FWorksWeather> Weather;
};

UCLASS()
class ARuinsWalker : public ACharacter
{
    GENERATED_BODY()
public:
    ARuinsWalker();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
    virtual void Landed(const FHitResult& Hit) override;
    void Place(int32 Index);
    void ChangeSite(int32 District,bool Playing=false,bool Renew=false,bool TwinHouses=false);
    void MoveToFeet(FVector Point,FRotator Aim);
    void SetMenu(bool Open);
    FVector Feet() const;
    const char* LocationName() const;
    bool bMenu=false,bMap=false,bClean=false,bDisplayRifle=true,bFigures=true;
    bool bShowFPS=false,bJog=false,bMoving=false,bLow=false;
    bool bThirdPerson=false;
    float InspectionHint=0.f;
    float Intro=6.f,AreaNotice=0.f,FrameMs=16.67f,Zoom=0.f,Sensitivity=.095f;
    int32 Selected=0;
    UPROPERTY() TObjectPtr<AWorksSite> Site;
    TSharedPtr<Arsenal::FRange> Range;
    TSharedPtr<Dispatch::FGame> Game;
private:
    friend class Arsenal::FRange;
    friend class Dispatch::FGame;
    friend class Dispatch::FFieldScene;
    friend struct Dispatch::FHouseSite;
    friend struct FSiteReview;
    friend struct FMovementStudy;
    void SetThirdPerson(bool enable);
    void HandleKeys(APlayerController& PC,float Dt);
    bool SprintRequested(bool Shift,bool StanceTap,bool HoldCrouch);
    bool IsProne() const;
    void UpdatePose(float Dt);
    void Step(float Loudness);
    void Walk(float Forward,float Right,bool Hurry,bool Duck,bool Leap);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Rifle;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Body;
    TSharedPtr<FMovementStudy> Study;
    UPROPERTY() TObjectPtr<UAudioComponent> Wind;
    UPROPERTY() TObjectPtr<UAudioComponent> Draft;
    UPROPERTY() TObjectPtr<UAudioComponent> RainBed;
    UPROPERTY() TObjectPtr<UAudioComponent> Eaves;
    UPROPERTY() TObjectPtr<USoundBase> FeetSounds[3];
    UPROPERTY() TObjectPtr<USoundBase> Paving[3];
    UPROPERTY() TObjectPtr<USoundBase> MetalSteps[3];
    UPROPERTY() TObjectPtr<USoundBase> Vault;
    UPROPERTY() TObjectPtr<USoundBase> WindSound;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> RangeAudio;
    UPROPERTY() TObjectPtr<USoundAttenuation> ImpactAudio;
    TSharedPtr<FSiteReview> Review;
    FString LastZone;
    double Gait=0.,Breath=0.,Speed=0.,Tilt=0.,Focus=0.,EyeHeight=163.,Impact=0.;
    double Lean=0.,Carry=0.,Stow=0.,YawInertia=0.,PitchInertia=0.,FloorLag=0.,PrevFloor=0.;
    double Exposure=1.;
    FVector Eye=FVector::ZeroVector;
    FRotator Look=FRotator::ZeroRotator;
    int32 Footstep=0;
    bool bStarted=false,bCrouchToggle=false,bBase=false,bInspect=false;
    bool bProneToggle=false,bSprintInterrupted=false;
};

UCLASS()
class ARuinsOverlay : public AHUD
{
    GENERATED_BODY()
public:
    ARuinsOverlay();
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UFont> DisplayFont;
    UPROPERTY() TObjectPtr<UFont> MonoFont;
};
