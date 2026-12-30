#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#if WITH_EDITOR
#include "AudioMixerBlueprintLibrary.h"
#endif

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Breakage;
using namespace Volga::Play;

void FHouseSite::Record()
{
    if(Take && Frame>=0 && Frame%Every==0)
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("shot%04d.png"),Frame/Every),false,false,false);
}

void FHouseSite::Film(FGame& game,double dt,FVector& eye,FRotator& look)
{
    const bool light=Take==3||Take==5,charge=Take==4;
    if(Frame==-36)
    {
        Target mark;
        const State state{Take==2?4u:charge?191u:light?(Take==3?3u:19u):14u};
        const Source source=light?Source::Pair:charge?Source::Charge:Source::Dive;
        if(!Select(*Site->Land,state,source,{5.49,charge?-10.64:-2.,1.62},-East,mark))
        {
            UE_LOG(LogTemp,Error,TEXT("HouseLab shot does not hit building"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("HouseLab seed %u mark %.2f %.2f %.2f second %.2f %.2f %.2f"),
            state.seed,mark.point.x,mark.point.y,mark.point.z,mark.second.x,mark.second.y,mark.second.z);
        Trial.target=mark;
        Start(Resolve(state,mark));
    }
    const double t=double(FMath::Max(0,Frame))/Rate-3.;
    Show(t);
    if(t<-1.29 && !charge)
    {
        const double s=(t+3.)/1.71;
        const auto fly=light?Heading.Vector():FVector(-.16,-.39,0.).GetSafeNormal();
        const auto side=FVector(-fly.Y,fly.X,0.);
        eye=Craft+side*(light?17.:14.6)+fly*((light?22.:14.)-s*(light?16.:10.))+
            FVector(0.,0.,light?-5.31:-7.6+4.1*s);
        look=(Craft+fly*.72-eye).Rotation();
        look.Roll=7.-11.*s;
        game.FOV=58.f;
    }
    else if(charge)
    {
        if(t<-1.84)
        {
            eye=FVector(5.83+.23*t,-11.11,.98-.19*t);
            look=(Unreal(Fall.hit)-eye).Rotation();
            game.FOV=58.f;
        }
        else
        {
            eye=FVector(7.335-.31*t,-4.28-.327*t,1.342+.065*t)+Shake;
            look=(FVector(4.66,-12.47,2.077)-eye).Rotation();
            game.FOV=71.f;
        }
    }
    else
    {
        eye=FVector(-2.31+.29*t,9.92-.108*t,8.93-.161*t)+Shake;
        look=(FVector(4.12,-12.72,5.49-.12*t)-eye).Rotation();
        game.FOV=72.f;
    }
    Viewer=eye;
    eye*=100.;
    Record();
    if(++Frame>=Rate*10)
    {
        if(Take)FPlatformMisc::RequestExit(false);
        else Frame=-36;
    }
}

// The first-person takes exercise the local match. Apart from the starting
// spot they supply only view angles, an order and normal movement input.
void FHouseSite::Rehearse(FGame& game)
{
    if(Take==14){Exercise(game);return;}
    const bool satchel=Take==10,light=Take==12,bots=Take==13;
    if(Frame==-36)
    {
        Reset(game,satchel?191u:light?3u:14u,bots);
        game.Clean=!bots && !light;
        if(satchel)
        {
            auto& initial=game.Local->state.men[0];
            initial.pos={5.49,-10.52,0.};
            initial.pitch=-.072;
        }
    }
    auto& lead=game.Local->state.men[0];
    const double seconds=double(Frame)/Rate;
    auto& input=game.Controls;
    input={};
    if(bots)
    {
        input.forward=seconds<4.?1.:0.;
        return;
    }
    game.Aim.yaw=-Pi*.5;
    game.Aim.pitch=satchel?-.072:.169;
    if(satchel)
    {
        game.Aim.pitch+=Smooth(1.,2.79,seconds)*.116-Smooth(6.,8.84,seconds)*.22+
            Smooth(9.4,11.,seconds)*.224;
        game.Aim.yaw-=Smooth(9.43,11.7,seconds)*.81;
        if(seconds>1.32 && seconds<5. && lead.pos.y< -5.1)input.forward=-1.;
        if(seconds>2.1 && seconds<3.45 && lead.pos.x>4.9)input.strafe=-.375;
        if(seconds>7.47 && lead.pos.y> -15.79)input.forward=1.;
    }
    else if(!light)
    {
        game.Aim.pitch+=Smooth(1.3,5.53,seconds)*.262-Smooth(6.62,8.44,seconds)*.443-
            Smooth(9.14,11.27,seconds)*.4+Smooth(11.55,12.89,seconds)*.466;
        if(seconds>8.32 && lead.pos.y> -10.21)input.forward=1.;
        if(Frame==Rate*12)input.tap|=ToggleProne;
        if(Frame==Rate*14)input.tap|=ToggleProne;
        if(seconds>14.47 && lead.pos.y> -15.43)input.forward=1.;
        game.Aim.yaw+=Smooth(15.79,17.93,seconds)*.462;
    }
    const auto choice=satchel?Source::Charge:light?Source::Pair:Source::Dive;
    const int mark=light?Rate*2:Rate;
    if(Frame<mark&&light)
    {
        Area=true;
        Valid=Breakage::Select(*Site->Land,Trial.structure,choice,lead.Eye(),Direction(game.Aim.yaw,game.Aim.pitch),Selected);
    }
    if(Frame==mark)
    {
        const bool valid=Breakage::Select(*Site->Land,Trial.structure,choice,lead.Eye(),
            Direction(game.Aim.yaw,game.Aim.pitch),Selected);
        if(!valid || !Call(game,Selected))UE_LOG(LogTemp,Error,TEXT("HouseLab failed to order attack %d"),Take);
    }
}

// Exercise the actual geometry swaps and the reset path in the Windows
// package, including a restart while the next strike is still being prepared.
void FHouseSite::Exercise(FGame& game)
{
    auto expect=[&](bool result,const TCHAR* what){
        Checks+=FString(result?TEXT("PASS "):TEXT("FAIL "))+what+TEXT("\n");
        if(!result)++Faults;
    };
    const auto open=[&](){return Site->Land->scene.Clear({5.49,-9.71,1.543},{5.49,-13.74,1.543});};
    const auto order=[&](){
        Target mark;
        return Breakage::Select(*Site->Land,Trial.structure,Source::Dive,game.Local->state.men[0].Eye(),
            Direction(game.Aim.yaw,game.Aim.pitch),mark) && Call(game,mark);
    };
    if(Frame==-36)
    {
        Reset(game,14,false);
        expect(AssetsReady,TEXT("Loaded dust material and five effects"));
        expect(!open(),TEXT("Street wall blocks a shot"));
    }
    if(Frame==0)
    {
        expect(order(),TEXT("Stuka at opening aim"));
        expect(Trial.busy && Pending.IsValid() && !open(),TEXT("Wall intact during warning"));
    }
    if(Frame==Rate*10)
    {
        expect(open() && Trial.structure.lost && Intact.IsValid() && !Pending,TEXT("Projectile crosses new opening"));
        // Both endpoints must be on the floor. The old wall coordinates
        // are now halfway up the rubble slope, above the street datum.
        const Vec street{4.98,-7.83,0.},inside{4.98,-15.79,0.};
        const auto& floor=Site->Land->floor;
        expect(floor.Path(street,inside) && floor.Path(inside,street),TEXT("Full-height breach in both directions"));
        expect(Trial.buried>0 && game.Local->state.men[0].Alive(),TEXT("Localized lethal collapse"));
    }
    if(Frame==Rate*11)
    {
        Reset(game,14,false);
        expect(!open() && !Ordered && !Trial.structure.lost,TEXT("Same-seed restart restores wall"));
        expect(order(),TEXT("Second sortie can start"));
        Reset(game,18,true);
        expect(!open() && Trial.live && !Pending && !Ordered,TEXT("Mode change cancels in-flight work"));
        expect(game.Local->state.InHome(0) && !order(),TEXT("Cannot call support inside protected start"));
    }
    if(Frame==Rate*13)
    {
        expect(game.Local->state.clock<RoundTime-1. && Trial.structure.lost==0 && !open(),
            TEXT("Fresh bot round keeps an intact house"));
        Reset(game,14,false);
        expect(!Trial.live && !open() && !Trial.busy,TEXT("Return to sandbox"));
    }
}
void FHouseSite::Review(FGame& game)
{
    if(Frame%Rate==0)
    {
        const auto& p=game.Local->state.men[0];
        UE_LOG(LogTemp,Display,TEXT("HouseLab %d [%.2f %.2f %.2f] hp %d stance %d | wounded %d killed %d"),
            Frame/Rate,p.pos.x,p.pos.y,p.pos.z,p.hp,p.stance,Trial.injuries,Trial.buried);
    }
    const int duration=Take==10?12:Take==11?18:Take==12||Take==14?14:12;
    int wait=0;
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")))
    {
        if(!Frame)UAudioMixerBlueprintLibrary::StartRecordingOutput(&game.Owner,float(duration)+1.f);
        if(Frame==Rate*duration)
            UAudioMixerBlueprintLibrary::StopRecordingOutput(&game.Owner,EAudioRecordingExportType::WavFile,
                FString::Printf(TEXT("House17-%d"),Take),TEXT(""));
        wait=64;
    }
#endif
    if(Frame<Rate*duration)Record();
    if(++Frame>=Rate*duration+wait)
    {
        const auto& p=game.Local->state.men[0];
        if((Take==10||Take==11) && (!p.Alive()||p.pos.y>-14.))
        {
            ++Faults;
            UE_LOG(LogTemp,Error,TEXT("HouseLab could not enter breach"));
        }
        if(Take==14)
        {
            Checks+=FString::Printf(TEXT("failures=%d\n"),Faults);
            FFileHelper::SaveStringToFile(Checks,*(Folder/TEXT("house-report.txt")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
        FPlatformMisc::RequestExitWithStatus(false,Faults?1:0);
    }
}
}
