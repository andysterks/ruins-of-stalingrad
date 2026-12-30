#include "Review.h"
#include "RuinsMode.h"
#include "MovementStudy.h"
#include "ProceduralMeshComponent.h"
#include "Art/FigureKit.h"
#include "Art/Works.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#if WITH_EDITOR
#include "AudioMixerBlueprintLibrary.h"
#include "ShaderCompiler.h"
#endif

FSiteReview::FSiteReview()
{
    bFilm=FParse::Param(FCommandLine::Get(),TEXT("WorksFilm"));
    bWalk=FParse::Param(FCommandLine::Get(),TEXT("WorksWalk"));
    bViews=FParse::Param(FCommandLine::Get(),TEXT("WorksViews"));
    Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(bViews?TEXT("Districts"):bFilm?TEXT("Tour"):bWalk?TEXT("Checks"):TEXT("Survey")));
    IFileManager::Get().MakeDirectory(*Directory,true);
}
void FSiteReview::Snapshot(const FString& label)
{
    FScreenshotRequest::RequestScreenshot(Directory/(label+TEXT(".png")),false,false,false);
    ++Shots;
}
void FSiteReview::Finish(ARuinsWalker& p)
{
    if(p.Site)
        Report+=FString::Printf(TEXT("triangles=%d collision=%d batches=%d setup=%.2fms\n"),
            p.Site->SurfaceCount,p.Site->SolidCount,p.Site->Batches,p.Site->BuildMs);
    else ++Errors;
    if(Samples.Num())
    {
        Samples.Sort();
        Report+=FString::Printf(TEXT("samples=%d medianMs=%.2f p95Ms=%.2f\n"),
            Samples.Num(),Samples[Samples.Num()/2],Samples[Samples.Num()*95/100]);
    }
    Report+=FString::Printf(TEXT("screens=%d failures=%d\n"),Shots,Errors);
    FFileHelper::SaveStringToFile(Report,*(Directory/TEXT("report.txt")));
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
void FSiteReview::Advance(ARuinsWalker& p,float dt)
{
    ++Frame;
#if WITH_EDITOR
    // A cold material cache must not put checkerboards in the survey.
    if(Frame==8 && GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
    if(bViews) { Views(p);return; }
    if(Frame<120) return;
    if(Frame==120)Report+=FString::Printf(TEXT("sampleHz=%d\n"),FMath::RoundToInt32(1.f/dt));
    if(bWalk) { Check(p); return; }
    if(bFilm) { Tour(p,dt); return; }
    if(Index>=27) {ReviewRange(p);return;}
    const auto now=FPlatformTime::Seconds();
    if(LastSecond>0. && Phase>3 && Phase<28) Samples.Add(float((now-LastSecond)*1000.));
    LastSecond=now;
    if(Phase==0)
    {
        switch(Index)
        {
        case 7: p.Place(0); p.Intro=6.f; p.bDisplayRifle=true; p.bClean=false;break;
        case 8: p.bMap=true;break;
        case 9: p.bMap=false; p.SetMenu(true);break;
        case 10: p.SetMenu(false);p.Place(0);p.Focus=1.;p.bClean=true;break;
        case 11: p.MoveToFeet({-1271.,-1698.,0.},{5.,87.,0.});break;
        case 12: p.MoveToFeet({235.,-121.,0.},{8.,188.,0.});break;
        case 13: p.MoveToFeet({-258.,-1156.,0.},{0.,0.,0.});break;
        case 14: p.MoveToFeet({801.,-413.,420.},{-7.,164.,0.});break;
        case 15: case 16: case 17: case 18: case 19: case 20: case 21: case 22:
            p.MoveToFeet({-1430.,-196.,0.},{1.,0.,0.});
            p.SetThirdPerson(true);
            p.Study->Recenter();
            p.Study->OrbitYaw=(Index==15)?0.:(Index==16)?92.:(Index==17)?-131.:
                (Index==18)?147.:(Index==19)?-95.:(Index==20)?107.:(Index==21)?-50.:0.;
            if(Index==21) p.MoveToFeet({200.,-1560.,124.},{14.,0.,0.});
            p.bClean=Index!=22;
            p.InspectionHint=6.f;
            p.bDisplayRifle=Index!=20;
            p.Focus=Index==18?1.:0.;
            p.Lean=Index==18?.75:0.;
            break;
        case 23: case 24:
            p.SetThirdPerson(false);p.bClean=true;
            p.MoveToFeet({138.,Index==23?-1560.:1560.,103.},{-4.,-5.,0.});break;
        case 25: case 26:
            p.MoveToFeet({865.,Index==25?-1485.:1485.,420.},{-3.,Index==25?46.:-46.,0.});break;
        default:
            p.Place(Index);
            p.bDisplayRifle=Index!=6;
            break;
        }
    }
    if(Index>=15 && Index<22) p.Walk(Index==18?0.f:1.f,0.f,Index==17||Index==20,Index==18,Index==19&&Phase==14);
    if(Index==23 || Index==24) p.Walk(.72f,.07f,false,false,false);
    if(Phase==29)
    {
        Report+=FString::Printf(TEXT("view %d: %s | %s\n"),Index,*p.Feet().ToString(),*p.Look.ToString());
        Snapshot(FString::Printf(TEXT("View%02d"),Index));
    }
    ++Phase;
    if(Phase>=35) { ++Index;Phase=0; }
}
void FSiteReview::Views(ARuinsWalker& p)
{
    if(Index>=Volga::DistrictCount*4) {Finish(p);return;}
    const int map=Index/4;
    const auto& area=Volga::Block(map);
    if(!Phase)
    {
        p.ChangeSite(map);
        p.GetCharacterMovement()->DisableMovement();
        p.Site->ShowFigures(false);
        if(p.Rifle) p.Rifle->SetHiddenInGame(true);
        if(!(Index%4))
            Report+=FString::Printf(TEXT("%s triangles=%d collision=%d cells=%d setup=%.2fms\n"),
                UTF8_TO_TCHAR(area.name),p.Site->SurfaceCount,p.Site->SolidCount,p.Site->Batches,p.Site->BuildMs);
        auto v=area.views[Index%4];
        p.Eye=FVector(v.eye.x,v.eye.y,v.eye.z)*100.;
        p.Look=(FVector(v.subject.x,v.subject.y,v.subject.z)*100.-p.Eye).Rotation();
    }
    if(Phase==28) Snapshot(FString::Printf(TEXT("View%02d"),Index));
    if(++Phase>=32){Phase=0;++Index;}
}
void FSiteReview::Check(ARuinsWalker& p)
{
    // Move the same character capsule using the same input function as the
    // player. Each leg starts independently to catch non-walkable seams.
    using namespace Volga;
    enum Kind { Travel, Stop, Leap, LowSprint, Duck, Stroll };
    struct Leg { const TCHAR* title; Vec from; Vec to; Kind action=Travel; };
    const Leg paths[]={
        {TEXT("yard breach"),{-15.,-2.2,0.},{9.,-2.2,0.}},
        {TEXT("reverse breach"),{8.4,2.41,0.},{-15.8,2.41,0.},Stroll},
        {TEXT("west stair up"),{-2.,-StairY,0.},{8.6,-StairY,WalkZ}},
        {TEXT("west stair down"),{8.7,-StairY,WalkZ},{-2.,-StairY,0.}},
        {TEXT("east stair up"),{-2.,StairY,0.},{8.6,StairY,WalkZ}},
        {TEXT("east stair down"),{8.7,StairY,WalkZ},{-2.,StairY,0.}},
        {TEXT("balcony"),{8.59,-17.,WalkZ},{8.59,17.,WalkZ}},
        {TEXT("cellar -> east"),{CellarX,-19.4,0.},{CellarX,19.42,0.}},
        {TEXT("cellar -> west"),{CellarX,19.4,0.},{CellarX,-19.42,0.}},
        {TEXT("yard to gatehouse"),{-13.7,-27.94,0.},{-3.24,-27.94,0.}},
        {TEXT("gatehouse doors"),{-5.7,-29.48,0.},{8.48,-29.48,0.}},
        {TEXT("gatehouse to hall"),{-3.56,-26.3,0.},{-3.56,-18.,0.}},
        {TEXT("yard to pumps"),{-15.9,28.12,0.},{8.5,28.12,0.}},
        {TEXT("pumps to hall"),{-3.51,28.,0.},{-3.51,18.,0.}},
        {TEXT("east side exit"),{5.98,19.,0.},{5.98,28.,0.}},
        {TEXT("west side exit"),{5.98,-19.,0.},{5.98,-28.,0.}},
        {TEXT("window collision"),{6.,.04,0.},{13.,.04,0.},Stop},
        {TEXT("railing collision"),{8.87,1.,WalkZ},{4.,1.,WalkZ},Stop},
        {TEXT("yard wall collision"),{-19.,1.,0.},{-25.,1.,0.},Stop},
        {TEXT("jump and land"),{-10.,-1.52,0.},{-4.16,-1.52,0.},Leap},
        {TEXT("shift breaks crouch"),{-11.,-2.1,0.},{-4.16,-2.1,0.},LowSprint},
        {TEXT("crouch walk"),{-12.,-1.87,0.},{-8.,-1.87,0.},Duck}
    };
    if (Index>=int(UE_ARRAY_COUNT(paths)))
    {
        // Exercise the actual controller key path too. Events stay inside
        // this test player, never routed through the operating system.
        auto* pc=CastChecked<APlayerController>(p.GetController());
        const auto key=[&](const FKey& k,bool down) {
            pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,
                down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        const auto expect=[&](bool ok,const TCHAR* name)
        {
            if(!ok) ++Errors;
            Report+=FString::Printf(TEXT("%s %s\n"),ok?TEXT("PASS"):TEXT("FAIL"),name);
        };
        if(KeyFrame>477) {CheckRange(p);return;}
        if(Phase++==0)
        {
            p.Place(0);
            p.bClean=false;
            p.bDisplayRifle=true;
            p.bFigures=true;
        }
        // The keyboard script is timed in sixtieths. Give every key change
        // a real input tick, even when rendering faster or slower than 60.
        const float dt=p.GetWorld()->GetDeltaSeconds();
        p.HandleKeys(*pc,dt);
        KeyTime+=60.*dt;
        if(KeyTime+1.e-4<KeyFrame+1.) return;
        if(KeyFrame>=275 && KeyFrame<=456 && FParse::Param(FCommandLine::Get(),TEXT("StanceViews")))
            Snapshot(FString::Printf(TEXT("Stance%03d"),KeyFrame));
        switch(KeyFrame++)
        {
        case 4:key(EKeys::W,true);break;
        case 37:
            expect(p.Feet().X>-1458. && p.GetVelocity().Size2D()>235.,TEXT("keyboard forward"));
            key(EKeys::C,true);break;
        case 39:key(EKeys::C,false);break;
        case 50:expect(p.bIsCrouched,TEXT("toggle crouch"));key(EKeys::LeftShift,true);break;
        case 67:
            expect(!p.bIsCrouched&&p.bJog&&p.GetVelocity().Size2D()>338.,TEXT("shift clears crouch"));
            key(EKeys::LeftShift,false);key(EKeys::W,false);break;
        case 72:key(EKeys::M,true);break;
        case 74:key(EKeys::M,false);break;
        case 77:expect(p.bMap&&!p.bMenu,TEXT("map opens"));key(EKeys::Seven,true);break;
        case 79:key(EKeys::Seven,false);break;
        case 85:
            expect(p.Selected==6&&!p.bMap&&p.Feet().Y<-1071.,TEXT("map jump to uniforms"));
            expect(p.bInspect&&p.Stow>.68,TEXT("clear view of both uniforms"));
            key(EKeys::P,true);key(EKeys::V,true);break;
        case 87:key(EKeys::P,false);key(EKeys::V,false);break;
        case 91:
            expect(!p.bFigures&&p.bDisplayRifle&&!p.bInspect,TEXT("hide figures and raise rifle"));
            key(EKeys::V,true);break;
        case 92:
            key(EKeys::V,false);
            key(EKeys::Escape,true);break;
        case 93:key(EKeys::Escape,false);break;
        case 97:
            expect(!p.bDisplayRifle,TEXT("stow rifle"));
            expect(p.bMenu,TEXT("escape opens controls"));key(EKeys::Escape,true);break;
        case 99:key(EKeys::Escape,false);break;
        case 102:expect(!p.bMenu,TEXT("escape returns to play"));key(EKeys::Three,true);break;
        case 104:key(EKeys::Three,false);break;
        case 109:
            expect(p.Selected==2&&p.Feet().Z>418.,TEXT("hotkey to gallery"));
            key(EKeys::V,true);key(EKeys::RightMouseButton,true);key(EKeys::Q,true);break;
        case 111:key(EKeys::V,false);break;
        case 139:
            expect(p.bDisplayRifle&&p.Zoom>.95f&&p.Tilt<-.9,TEXT("focus and lean"));
            key(EKeys::Q,false);key(EKeys::RightMouseButton,false);break;
        case 155:
            pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,
                66.f,dt,1,FPlatformTime::Cycles64()));
            pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseY,
                -22.f,dt,1,FPlatformTime::Cycles64()));
            break;
        case 161:
            Report+=FString::Printf(TEXT("Control rotation %s\n"),*pc->GetControlRotation().ToString());
            expect(FMath::Abs(FRotator::NormalizeAxis(pc->GetControlRotation().Yaw)+131.)>2. &&
                FMath::Abs(FRotator::NormalizeAxis(pc->GetControlRotation().Pitch)+12.)>1.,TEXT("mouse delta yaw and pitch"));
            expect(p.Paving[0] && p.MetalSteps[2] && p.FeetSounds[1] && p.WindSound && p.Vault,TEXT("audio content"));
            expect(p.Site && p.Rifle,TEXT("world and rifle"));
            expect(p.Site && p.Site->ExposureAt({-1495.,-90.,168.})>.72 &&
                p.Site->ExposureAt({125.,-2930.,150.})<.28 &&
                p.Site->ExposureAt({-1850.,0.,-175.})==0.,TEXT("rain in yard, shelter indoors and underground"));
            expect(!p.bThirdPerson && !p.Study && p.Body.IsEmpty(),TEXT("first person by default, no inspection rig allocated"));
            p.MoveToFeet({-1450.,-195.,0.},{0.,0.,0.});
            key(EKeys::T,true); break;
        case 164:key(EKeys::T,false);break;
        case 169:
            expect(p.bThirdPerson && p.Study && p.Study->bExterior && p.Body.Num()==Volga::PieceCount &&
                p.Rifle->bHiddenInGame && !p.Body[Volga::Tunic]->bHiddenInGame,TEXT("T shows the body and hides the first-person arms"));
            if(!p.bThirdPerson || !p.Study) { Finish(p);break; }
            expect(FVector::Dist2D(p.Study->Camera,p.Feet())>312.,TEXT("third person starts behind the soldier"));
            for(const auto& part:p.Body) if(part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) ++Errors;
            key(EKeys::W,true);key(EKeys::LeftAlt,true);break;
        case 172:
            pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,
                450.f,dt,1,FPlatformTime::Cycles64()));
            break;
        case 178:
            expect(FMath::Abs(p.Study->OrbitYaw)>36. && FMath::Abs(pc->GetControlRotation().Yaw)<.1,
                TEXT("Alt mouse orbits without steering"));
            key(EKeys::LeftAlt,false);key(EKeys::MouseScrollUp,true);break;
        case 181:key(EKeys::MouseScrollUp,false);break;
        case 198:
            expect(p.Study->Distance<340. && FMath::Abs(p.Study->OrbitYaw)>36.,TEXT("scroll zoom and persistent orbit angle"));
            expect(p.Feet().X>-1390. && FMath::Abs(p.Feet().Y+195.)<2. &&
                FMath::Abs(p.GetVelocity().Size2D()-279.)<2.,TEXT("full walking speed along the original heading"));
            expect(FMath::Abs(p.Body[Volga::Boot]->GetComponentLocation().X-
                p.Body[Volga::Boot+Volga::SideCount]->GetComponentLocation().X)>1.,TEXT("moving feet have independent poses"));
            key(EKeys::MiddleMouseButton,true);key(EKeys::LeftControl,true);break;
        case 200:key(EKeys::MiddleMouseButton,false);break;
        case 221:
            expect(p.Study->OrbitYaw==0. && p.Study->Distance==352.,TEXT("reset to follow view"));
            expect(p.bIsCrouched && p.Body[Volga::Helmet]->GetComponentLocation().Z-p.Feet().Z<118.,
                TEXT("crouching lowers the third-person soldier"));
            key(EKeys::LeftControl,false);key(EKeys::W,false);break;
        case 234:
            p.MoveToFeet({-2095.,100.,0.},{0.,0.,0.});break;
        case 239:
            expect(p.Study->bExterior && p.Study->Camera.X>-2266. && p.Study->Camera.X<-2190.,
                TEXT("camera retracts in front of yard wall"));
            p.MoveToFeet({-2210.,100.,0.},{0.,0.,0.});break;
        case 244:
            expect(!p.Study->bExterior && p.Body[Volga::Helmet]->bHiddenInGame &&
                !p.Rifle->bHiddenInGame,TEXT("against wall fall back to unobstructed eyes"));
            p.Place(0);break;
        case 252:
            expect(p.Study->bExterior && !p.Body[Volga::Tunic]->bHiddenInGame,TEXT("return to third person in open space"));
            p.MoveToFeet({-319.,-215.,0.},{0.,0.,0.});
            p.Study->OrbitYaw=-90.;p.Study->OrbitPitch=3.;break;
        case 260:
            expect(p.Study->bExterior && p.Study->Camera.Y>92.,TEXT("side view clears the workbench"));
            key(EKeys::T,true);break;
        case 262:key(EKeys::T,false);break;
        case 266:
            expect(!p.bThirdPerson && !p.Rifle->bHiddenInGame &&
                p.Body[Volga::Tunic]->bHiddenInGame,TEXT("T restores first person with no duplicate body"));
            p.MoveToFeet({-1450.,-195.,0.},{0.,0.,0.});
            key(EKeys::T,true);key(EKeys::W,true);key(EKeys::LeftShift,true);break;
        case 269:key(EKeys::T,false);p.Study->OrbitYaw=-90.;break;
        case 297:
            expect(p.bJog && p.GetVelocity().Size2D()>355.,TEXT("range sprint before crouch"));
            key(EKeys::C,true);break;
        case 299:key(EKeys::C,false);break;
        case 323:
            expect(p.bIsCrouched && !p.IsProne() && !p.bJog && p.GetVelocity().Size2D()<132.,
                TEXT("range C cancels sprint even with Shift held"));
            key(EKeys::Z,true);break;
        case 325:key(EKeys::Z,false);break;
        case 357:
            expect(p.IsProne() && p.EyeHeight<40. && p.GetVelocity().Size2D()>40. && p.GetVelocity().Size2D()<85.,
                TEXT("range Z lowers camera and permits crawling with Shift held"));
            expect(p.Study->bExterior && p.Body[Volga::Helmet]->GetComponentLocation().Z-p.Feet().Z<51.
                && p.Body[Volga::Boot]->GetComponentLocation().X-p.Feet().X<-94.,TEXT("third-person crawl lies flat"));
            key(EKeys::LeftShift,false);break;
        case 364:
            expect(p.IsProne(),TEXT("releasing Shift preserves prone"));
            key(EKeys::RightShift,true);break;
        case 385:
            expect(p.bJog && !p.bIsCrouched,TEXT("new Shift press sprints from prone"));
            key(EKeys::Z,true);break;
        case 387:key(EKeys::Z,false);break;
        case 392:key(EKeys::W,false);break;
        case 422:
            expect(p.IsProne() && !p.bJog && p.EyeHeight<40.,TEXT("Z interrupts sprint directly"));
            key(EKeys::C,true);break;
        case 424:key(EKeys::C,false);break;
        case 444:
            expect(p.bIsCrouched && !p.IsProne() && p.EyeHeight>88.,TEXT("C raises prone to crouch"));
            key(EKeys::RightShift,false);key(EKeys::SpaceBar,true);break;
        case 446:key(EKeys::SpaceBar,false);break;
        case 456:
            expect(!p.bIsCrouched && p.GetCharacterMovement()->IsMovingOnGround(),TEXT("Space rises without jumping"));
            key(EKeys::T,true);break;
        case 458:key(EKeys::T,false);break;
        case 477:
            p.Place(0);p.bFigures=true;Phase=0;KeyTime=0.;break;
        default:break;
        }
        return;
    }
    const auto& leg=paths[Index];
    const auto loc=[](Vec v){return FVector(v.x,v.y,v.z)*100.;};
    const FVector from=loc(leg.from),to=loc(leg.to),travel=(to-from).GetSafeNormal2D();
    const double length=FVector::Dist2D(from,to);
    if(Phase==0)
    {
        p.MoveToFeet(from,travel.Rotation());
        MinZ=1.e8;MaxZ=-1.e8;Elapsed=0.;bLowSeen=false;
    }
    ++Phase;
    if(Phase<8) return;
    const double dt=p.GetWorld()->GetDeltaSeconds();
    const auto feet=p.Feet();
    const double covered=FVector::DotProduct(feet-from,travel);
    MaxZ=std::max(MaxZ,feet.Z);MinZ=std::min(MinZ,feet.Z);
    if(p.bIsCrouched && p.EyeHeight<107.) bLowSeen=true;
    const double limit=length/(leg.action==Duck?114.:leg.action==Stroll?251.:398.)+1.6;
    const bool stop=leg.action==Stop;
    if (covered>=length-8. || Elapsed>limit)
    {
        bool ok=FVector::Dist2D(feet,to)<16. && FMath::Abs(feet.Z-to.Z)<15.;
        if (stop) ok=covered>45. && covered<length-54. && FMath::Abs(feet.Z-from.Z)<8.;
        if (Index==7||Index==8) ok=ok&&MinZ< -327.;
        if (leg.action==Leap) ok=ok&&MaxZ>37.;
        if (leg.action==LowSprint) ok=ok&&bLowSeen&&!p.bIsCrouched&&p.GetVelocity().Size2D()>400.;
        if (leg.action==Duck) ok=ok&&bLowSeen&&p.bIsCrouched;
        if(!ok) ++Errors;
        Report+=FString::Printf(TEXT("%s %-23s %.2fs | end %.2f %.2f %.2f  heights %.2f..%.2f\n"),
            ok?TEXT("PASS"):TEXT("FAIL"),leg.title,Elapsed,feet.X*.01,feet.Y*.01,feet.Z*.01,MinZ*.01,MaxZ*.01);
        ++Index;Phase=0;
        return;
    }
    const bool low=leg.action==Duck || leg.action==LowSprint;
    const bool sprint=(leg.action!=Duck && leg.action!=Stroll && (leg.action!=LowSprint || Elapsed>.56));
    p.Walk(1.f,0.f,sprint,low,leg.action==Leap && Phase==11);
    Elapsed+=dt;
}
void FSiteReview::Tour(ARuinsWalker& p,float dt)
{
#if WITH_EDITOR
    // Fixed-time traversal at 30 fps, using real movement, lighting and audio.
    // All cuts land at valid walkable coordinates in a single loaded level.
    using namespace Volga;
    const int frame=Frame-120;
    const int count=36*30;
    if(frame==0)
        UAudioMixerBlueprintLibrary::StartRecordingOutput(&p,38.f);
    if(frame>=count)
    {
        if(frame==count)
            UAudioMixerBlueprintLibrary::StopRecordingOutput(&p,EAudioRecordingExportType::WavFile,TEXT("MachineWorks"),TEXT(""));
        if(frame>=count+72) Finish(p);
        return;
    }
    const double t=frame/30.;
    auto cut=[&](int when,Vec feet,double yaw,double angle,bool prop=true)
    {
        if(frame!=when*30) return;
        p.bDisplayRifle=prop;
        p.MoveToFeet(FVector(feet.x,feet.y,feet.z)*100.,FRotator(angle,yaw,0.));
        p.Stow=prop?0.:1.;
        p.bClean=when!=0;
        p.Intro=when==0?4.8f:0.f;
    };
    const auto track=[&](double yaw,double angle,double travel,double pace)
    {
        if(auto* controller=p.GetController()) controller->SetControlRotation(FRotator(angle,yaw,0.));
        const Vec d=Direction((travel-yaw)*Deg);
        p.Walk(float(pace*d.x),float(pace*d.y/.9),false,false,false);
    };
    if(t<5.)
    {
        cut(0,Stops[0].feet,4.,7.);
        track(4.+10.*Smooth(2.,4.7,t),7.+2.*Smooth(.7,2.8,t)-10.*Smooth(2.8,4.9,t),
            -6.6,.89*Smooth(.59,1.4,t));
    }
    else if(t<12.)
    {
        const double u=t-5.;
        cut(5,{-15.2,-2.15,0.},0.,0.);
        p.SetThirdPerson(true);
        p.Study->OrbitYaw=-7.-85.*Smooth(.25,3.4,u)+19.*Smooth(4.9,7.,u);
        p.Study->Distance=325.;
        p.Study->OrbitPitch=3.;
        p.Walk(float(Smooth(.3,.86,u)*(1.-Smooth(5.68,6.1,u))),0.f,u>2.9 && u<5.65,false,frame==281);
    }
    else if(t<17.)
    {
        const double u=t-12.;
        cut(12,{-2.01,-StairY,0},0.,6.);
        if(frame==360) p.Study->Recenter();
        if(frame==417) p.SetThirdPerson(false);
        track(0.,6.+8.*Smooth(.45,2.,u)-18.*Smooth(1.95,2.44,u)+6.*Smooth(3.,4.2,u),
            0.,.935*(1.-Smooth(3.91,4.28,u)));
    }
    else if(t<22.)
    {
        const double u=t-17.;
        if(frame==510) p.SetThirdPerson(false);
        cut(17,{8.56,-10.2,WalkZ},46.,-4.,false);
        track(46.+114.*Smooth(.43,4.81,u),-4.-5.*Smooth(1.,3.,u),90.,.73);
    }
    else if(t<27.)
    {
        const double u=t-22.;
        cut(22,{CellarX,-17.98,0.},90.,-19.);
        track(90.+3.2*std::sin(u*1.25),-19.+22.*Smooth(.6,3.8,u),90.,.96);
    }
    else if(t<33.)
    {
        const double u=t-27.;
        cut(27,{-5.5,1.86,0.},0.,1.);
        p.SetThirdPerson(true);
        p.Study->OrbitYaw=135.+49.*Smooth(.0,5.6,u);
        p.Study->OrbitPitch=2.;
        p.Study->Distance=312.-42.*Smooth(2.9,4.,u)+55.*Smooth(4.5,5.7,u);
        p.Focus=u>2.9 && u<4.68?1.:0.;
        p.Lean=u>3.36 && u<4.42?-1.:0.;
        p.Walk(float((1.-Smooth(2.59,3.09,u))-.78*Smooth(5.1,5.67,u)),0.f,false,u>.8 && u<4.91,false);
    }
    else
    {
        const double u=t-33.;
        cut(33,{-13.87,-1.48,0.},3.,-2.,false);
        p.Study->OrbitYaw=31.-49.*Smooth(-.45,3.8,u);
        p.Study->OrbitPitch=5.;
        p.Study->Distance=345.+54.*Smooth(-.5,3.37,u);
        track(3.,-2.+19.*Smooth(0.,3.,u),3.,.95);
    }
    if(frame%30==0) Report+=FString::Printf(TEXT("%d | %s | %s\n"),frame,*p.Feet().ToString(),*p.GetControlRotation().ToString());
    Snapshot(FString::Printf(TEXT("Frame-%04d"),frame));
#else
    Finish(p);
#endif
}
