#include "Review.h"
#include "RuinsMode.h"
#include "Combat/Range.h"
#include "Art/Works.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundBase.h"

using namespace Arsenal;

void FSiteReview::CheckRange(ARuinsWalker& p)
{
    using namespace Volga;
    const auto expect=[&](bool ok,const TCHAR* name)
    {
        if(!ok) ++Errors;
        Report+=FString::Printf(TEXT("%s %s\n"),ok?TEXT("PASS"):TEXT("FAIL"),name);
    };
    if(!p.Range) { expect(false,TEXT("firing range created"));Finish(p);return; }
    auto& r=*p.Range;
    auto& men=r.Company;
    auto& first=men.Men[2];
    auto* pc=CastChecked<APlayerController>(p.GetController());
    const auto key=[&](const FKey& k,bool down) {
        pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,
            down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    const auto look=[&](FVector point){pc->SetControlRotation((point*100.-p.Eye).Rotation());};
    const double dt=p.GetWorld()->GetDeltaSeconds();
    p.HandleKeys(*pc,float(dt));
    KeyTime+=60.*dt;
    // Advance on elapsed time even if a single render covers two 60 Hz cues.
    while(Phase+1<=KeyTime+1.e-4) switch(Phase++)
    {
        case 0:
        {
            expect(p.Site->Soot&&p.Site->Hot&&p.Site->Paint&&r.Arm&&r.Strip&&r.Held&&r.Slider,TEXT("combat art and materials"));
            bool loaded=p.RangeAudio.Num()==SoundCount;
            for(auto sound:p.RangeAudio) loaded=loaded && sound && sound->Duration>.093;
            expect(loaded,TEXT("combat audio"));
            const auto saved=men.Seed;
            int fallback=0;
            for(uint32 i=0;i<16;++i)
            {
                men.Scatter(*p.Site,18561+i*9762,p.Feet()*.01);
                fallback+=men.Fallbacks;
            }
            men.Scatter(*p.Site,saved,p.Feet()*.01);
            Report+=FString::Printf(TEXT("Placement fallbacks %d across 16 layouts\n"),fallback);
            expect(fallback==0,TEXT("random positions across the factory"));
            r.Reset(false);
            expect(men.Remaining()==Population,TEXT("all targets reset"));
            const auto& site=*p.Site->ShotSurface;
            expect(site.Clear({8.1,.62,4.965},{6.25,.62,4.965}),TEXT("projectiles pass through open railing"));
            expect(!site.Clear({8.1,.62,5.28},{6.25,.62,5.28}),TEXT("iron handrail intercepts a round"));
            expect(!site.Clear({-18.5,1.,-1.44},{-18.5,1.,1.5}),TEXT("cellar ceiling blocks blast"));
            bool poses=true;
            for(const auto& person:men.Men)
            {
                for(const auto& transform:person.Pose)
                    poses=poses && transform.IsValid();
                const auto h=person.Pins[FSoldier::Crown].P;
                for(const FVector v:{FVector::RightVector,-FVector::RightVector,FVector::ForwardVector,-FVector::ForwardVector,-FVector::UpVector})
                {
                    FContact contact{.64};
                    if(!men.Trace(h-v*.37,v,contact) || contact.Part!=Helmet)
                    {
                        Report+=FString::Printf(TEXT("Pose %s ray %s reached %d\n"),*h.ToString(),*v.ToString(),contact.Part);
                        poses=false;
                    }
                }
            }
            expect(poses,TEXT("front side and overhead helmet contacts follow pose"));
            look(first.Pins[FSoldier::Crown].P);
            break;
        }
        case 4:key(EKeys::LeftMouseButton,true);break;
        case 10:
            expect(r.Fired==1 && r.Kit.Rounds==4,TEXT("trigger spends one round"));
            expect(!first.Alive() && first.Wound==EWound::Head && r.Down==1,TEXT("headshot releases support immediately"));
            expect(r.Fx.Count(EDebris::Spray)>0,TEXT("fatal spatter"));
            key(EKeys::LeftMouseButton,false);break;
        case 13:key(EKeys::LeftMouseButton,true);break;
        case 17:key(EKeys::LeftMouseButton,false);break;
        case 42:
            expect(r.Fired==1 && r.Kit.Bolt()>.87,TEXT("bolt cycles and prevents double fire"));
            break;
        case 72:key(EKeys::R,true);break;
        case 74:key(EKeys::R,false);break;
        case 123:
            expect(r.Kit.Reloading && !r.Strip->bHiddenInGame,TEXT("reload clip visible"));
            expect(first.Pins[FSoldier::Crown].P.Z<.62 && first.Pins[FSoldier::Crown].P.Z>.025 &&
                first.HadContact && !first.Broken,TEXT("headshot settles intact at ground level"));
            expect(FVector::Dist(first.Pins[FSoldier::Barrel].P,first.Pins[FSoldier::Wrist].P)>.42,
                TEXT("rifle falls independently"));
            break;
        case 226:
            expect(first.Pins[FSoldier::Crown].V.Size()<.38 &&
                first.Pins[FSoldier::WaistL].V.Size()<.38,TEXT("body dissipates energy after landing"));
            break;
        case 228:
        {
            expect(!r.Kit.Reloading && r.Kit.Rounds==5,TEXT("reload refills clip"));
            r.Reset(false);
            const FVector shin=first.Pose[Shin].TransformPosition({0,0,-.19});
            look(shin);
            break;
        }
        case 232:key(EKeys::LeftMouseButton,true);break;
        case 234:key(EKeys::LeftMouseButton,false);break;
        case 243:
        {
            expect(first.Life==53 && first.Wound==EWound::Leg && first.SinceHit<.44,TEXT("nonfatal leg wound"));
            expect(r.Fx.Count(EDebris::Spray)>5 && r.Fx.Count(EDebris::Blood)>0,TEXT("nonfatal blood spray and marks"));
            auto arm=men.Men[0];
            arm.Strike(Sleeve,arm.Pins[FSoldier::Elbow].P,{1,0,0});
            expect(arm.Alive()&&arm.Wound==EWound::Arm,TEXT("sleeve hit leaves a reaction window"));
            key(EKeys::G,true);
            break;
        }
        case 245:key(EKeys::G,false);break;
        case 265:
            expect(r.Kit.Ready() && !r.Arm->bHiddenInGame && p.Rifle->bHiddenInGame,TEXT("G selects visible grenade and stows rifle"));
            key(EKeys::LeftMouseButton,true);break;
        case 283:
            expect(r.Kit.Prepared && r.Arc.Num()>2 && !r.Thrown,TEXT("hold shows a predicted throw with no live fuse"));
            key(EKeys::LeftMouseButton,false);break;
        case 312:
            expect(!r.Kit.Prepared && r.Thrown==1 && r.Bombs[0].Fuse>2.,TEXT("release starts flight and fuse"));
            break;
        case 485:
        {
            expect(r.Exploded==1 && r.Bounced>=1,TEXT("grenade bounces and bursts once"));
            r.Reset(false);
            const FVector point=first.Post.Base+FVector(.33,0.,.088);
            r.BlastAt(point);
            expect(!first.Alive()&&first.Broken,TEXT("severe nearby blast releases limbs"));
            expect(men.Men[19].Alive()&&men.Men[20].Alive(),TEXT("separate cellar remains safe"));
            break;
        }
        case 507:
        {
            const auto& pins=first.Pins;
            expect(FVector::Dist(pins[FSoldier::Hip].P,pins[FSoldier::WaistL].P)>.16 ||
                FVector::Dist(pins[FSoldier::Hip+FSoldier::Stride].P,pins[FSoldier::WaistR].P)>.16,TEXT("separated limb carries outward momentum"));
            break;
        }
        case 701:
        {
            bool valid=true;
            for(const auto& pin:first.Pins)
                valid=valid&&!pin.P.ContainsNaN()&&pin.P.Z>-.2&&pin.P.Z<1.92;
            expect(valid,TEXT("debris remains finite on the actual floor"));
            key(EKeys::F5,true);break;
        }
        case 704:key(EKeys::F5,false);break;
        case 709:
            expect(men.Seed==194210u&&men.Remaining()==Population&&!r.Exploded&&!r.Fired&&!r.Fx.Count(EDebris::Blood),TEXT("F5 restores original layout and clears effects"));
            key(EKeys::F6,true);break;
        case 711:key(EKeys::F6,false);break;
        case 715:
            expect(men.Seed!=194210u && men.Remaining()==Population,TEXT("F6 shuffles the full set"));
            Finish(p);break;
        default:break;
    }
}

void FSiteReview::ReviewRange(ARuinsWalker& p)
{
    auto& r=*p.Range;
    const auto& first=r.Company.Men[2];
    const auto look=[&](FVector point){p.GetController()->SetControlRotation((point*100.-p.Eye).Rotation());};
    const auto capture=[&](){Snapshot(FString::Printf(TEXT("View%02d"),Index++));};
    switch(Phase++)
    {
        case 0:
            p.Place(0);p.bClean=false;p.bShowFPS=true;p.Focus=0.;
            r.Reset(false);r.Toast=0.;
            break;
        case 20:look(first.Pins[FSoldier::Knee].P);break;
        case 26:capture();break;
        case 30:r.Trigger=true;break;
        case 37:case 48:capture();break;
        case 100:r.TopOff=true;break;
        case 170:capture();break;
        case 257:look(first.Pins[FSoldier::Crown].P);p.Focus=1.;break;
        case 290:capture();break;
        case 294:r.Trigger=true;break;
        case 303:case 327:capture();break;
        case 341:p.Focus=0.;look(first.Post.Base+FVector(0,0,.27));break;
        case 406:capture();break;
        case 415:r.Reset(false);r.Next=true;break;
        case 454:capture();r.Trigger=true;break;
        case 485:capture();break;
        case 500:r.Released=true;break;
        case 545:capture();break;
        case 693:capture();break;
        case 701:r.Reset(false);p.bClean=true;break;
        case 729:r.BlastAt(first.Post.Base+FVector(.11,.43,.25));break;
        case 735:case 763:case 830:case 940:capture();break;
        case 951:Finish(p);break;
        default:break;
    }
}
