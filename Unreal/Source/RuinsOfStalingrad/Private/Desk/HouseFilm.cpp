#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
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
    const bool light=Take==3||Take==5||Take==8,charge=Take==4;
    const auto sideOfStreet=Take==7||Take==8?East16:West17;
    if(Frame==-36)
    {
        Target mark;
        const auto homes=Structures(Take==2?4u:charge?191u:Take==3?3u:Take==5?19u:Take==7?7u:14u);
        const auto state=homes[sideOfStreet];
        const Source source=light?Source::Pass:charge?Source::Charge:Source::Dive;
        if(!Select(*Site->Land,homes,source,Orient(sideOfStreet,{5.49,charge?-10.64:-2.,1.62}),
            Orient(sideOfStreet,-East),mark))
        {
            UE_LOG(LogTemp,Error,TEXT("HouseLab shot does not hit building"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        for(int i=0;i<mark.Count();++i)
        {
            const auto p=mark.At(i);
            UE_LOG(LogTemp,Display,TEXT("HouseLab %d seed %u drop %d at %.2f %.2f %.2f"),
                Number(mark.side),state.seed,i+1,p.x,p.y,p.z);
        }
        Trial.structures=homes;
        Trial.target=mark;
        Start(*this,Resolve(state,mark));
    }
    const double t=double(FMath::Max(0,Frame))/Rate-3.;
    const int now=int(std::floor(t*TickRate+.00001));
    Trial.structures[sideOfStreet].lost=Fall.At(now);
    ApplyFacade(Trial.structures,Fall.carriage.At(now),Trial.craters);
    const auto rubble=Fall.Landed(now);
    const int prior=int(std::floor((t-1./Rate)*TickRate+.00001));
    if(rubble.any() && rubble!=Fall.Landed(prior))
    {
        auto ground=Fall.end;
        ground.lost=rubble;
        auto& pile=Piles[sideOfStreet];
        if(pile)pile->DestroyComponent();
        pile=Site->MakeSection(Debris(sideOfStreet,ground).main,Damp);
    }
    Show(t,Viewer);
    if(t<-1.29 && !charge)
    {
        const double s=(t+3.)/1.71;
        const auto fly=light?Heading.Vector():Unreal(Orient(sideOfStreet,{-.16,-.39,0.})).GetSafeNormal();
        const auto side=FVector(-fly.Y,fly.X,0.);
        eye=Craft+side*(light?18.4:14.6)+fly*((light?20.:14.)-s*(light?18.:10.))+
            FVector(0.,0.,light?-7.61:-7.6+4.1*s);
        const auto focus=Craft+fly*.72-FVector::UpVector*(light?2.16*Smooth(.18,1.,s):0.);
        look=(focus-eye).Rotation();
        look.Roll=7.-11.*s;
        game.FOV=58.f;
    }
    else if(charge)
    {
        if(t<-1.84)
        {
            eye=FVector(5.83+.23*t,-11.11,.98-.19*t);
            look=(Unreal(Fall.strike.point)-eye).Rotation();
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
        eye=Unreal(Orient(sideOfStreet,{-2.31+.29*t,9.92-.108*t,8.93-.161*t}))+Shake;
        look=(Unreal(Orient(sideOfStreet,{4.12,-12.72,5.49-.12*t}))-eye).Rotation();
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
#if WITH_EDITOR
    if(Take>=35 && Take<=41){TrailerSetup(game);return;}
#endif
    if(Take>=18){TestField(game);return;}
    if(Take==14){Exercise(game);return;}
    // Record a real shortcut launch, preserving the selected mode and seed.
    if(Take==17)return;
    const bool row=Take==16;
    const bool satchel=Take==10||row,light=Take==12,bots=Take==13||Take==15;
    if(Frame==-36)
    {
        Reset(game,row?19u:satchel?191u:light?3u:Take==15?7u:14u,bots);
        game.Clean=!bots && !light && !satchel;
        if(satchel)
        {
            auto& initial=game.Local->state.men[0];
            initial.pos={5.49,-10.52,0.};
            initial.pitch=-.072;
        }
    }
    auto& lead=game.Local->state.men[0];
    const double seconds=double(Frame)/Rate-(satchel?5.:0.);
    auto& input=game.Controls;
    const auto pending=input.tap;
    input={};
    input.tap=pending;
    if(bots)
    {
        input.forward=seconds<4.?1.:0.;
        return;
    }
    game.Aim.yaw=-Pi*.5;
    game.Aim.pitch=satchel?-.072:.169;
    if(row)
    {
        // Plant the first charge, back away, and walk to the next span.
        // Use the normal placement/fuse and movement clocks for both holes.
        const double t=double(Frame)/Rate;
        if(Frame==Rate || Frame==Rate*17)Holding=true;
        if(t>6.2 && t<10. && lead.pos.y< -5.4)input.forward=-1.;
        if(t>12.6 && t<16.7)
        {
            input.strafe=Clamp((1.42-lead.pos.x)*1.8,-1.,1.);
            if(t>14.26)input.forward=Clamp((lead.pos.y+10.6)*1.8,-1.,1.);
        }
        if(t>22.23 && t<27. && lead.pos.y< -4.38)input.forward=-1.;
        game.Aim.pitch+=Smooth(6.6,9.55,t)*.273-Smooth(12.6,15.56,t)*.273+
            Smooth(22.29,25.61,t)*.47-Smooth(28.1,32.6,t)*.392;
        game.Aim.yaw+=.24*Smooth(22.63,25.61,t);
        return;
    }
    if(satchel)
    {
        if(Frame==Rate)Holding=true;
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
    if(satchel)return;
    const auto choice=light?Source::Pass:Source::Dive;
    const int mark=light?Rate*2:Rate;
    if(Frame<mark&&light)
    {
        Area=true;
        Valid=Breakage::Select(*Site->Land,Trial.structures,choice,lead.Eye(),Direction(game.Aim.yaw,game.Aim.pitch),Selected);
        Spot=Selected.order.Flat();
    }
    if(Frame==mark)
    {
        const bool valid=Breakage::Select(*Site->Land,Trial.structures,choice,lead.Eye(),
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
    // Drive the real in-game key path offscreen, including a trigger press
    // while both hands are busy. The test never manipulates the OS cursor.
    const auto key=[&](const FKey& k,bool down){
        auto* pc=CastChecked<APlayerController>(game.Owner.GetController());
        pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,
            down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    const auto open=[&](){return Site->Land->scene.Clear({5.49,-9.71,1.543},{5.49,-13.74,1.543});};
    const auto order=[&](){
        Target mark;
        return Breakage::Select(*Site->Land,Trial.structures,Source::Dive,game.Local->state.men[0].Eye(),
            Direction(game.Aim.yaw,game.Aim.pitch),mark) && Call(game,mark);
    };
    if(Frame==-36)
    {
        Reset(game,14,false);
        expect(AssetsReady,TEXT("Loaded dust material and all demolition sounds"));
        expect(!open(),TEXT("Street wall blocks a shot"));
    }
    if(Frame==0)
    {
        expect(order(),TEXT("Stuka at opening aim"));
        expect(Trial.busy && Pending.IsValid() && !open(),TEXT("Wall intact during warning"));
    }
    if(Frame==Rate*10)
    {
        expect(open() && Trial.structures[West17].lost.any() && Intact.IsValid() && !Pending,TEXT("Projectile crosses new opening"));
        // Both endpoints must be on the floor. The old wall coordinates
        // are now halfway up the rubble slope, above the street datum.
        Vec street{4.98,-7.83,0.},inside{4.98,-15.79,0.};
        const auto& floor=Site->Land->floor;
        expect(floor.CanStand(street,FullHeight,2.24) && floor.CanStand(inside,FullHeight,2.24) &&
            floor.Path(street,inside) && floor.Path(inside,street),TEXT("Full-height breach in both directions"));
        expect(Trial.buried>0 && game.Local->state.men[0].Alive(),TEXT("Localized lethal collapse"));
    }
    if(Frame==Rate*12)
    {
        CrossStreet(game);
        expect(ViewHouse==East16 && !Trial.live,TEXT("Switch sides without rebuilding"));
        expect(!Site->Land->scene.Clear({-5.49,9.71,1.543},{-5.49,13.74,1.543}),TEXT("East still intact"));
        Target mark;
        expect(Breakage::Select(*Site->Land,Trial.structures,Source::Pass,game.Local->state.men[0].Eye(),
            Direction(game.Aim.yaw,game.Aim.pitch),mark) && mark.side==East16 && mark.Count()==4 &&
            Call(game,mark),TEXT("Four-bomb run on the opposite house"));
    }
    if(Frame==Rate*22)
    {
        expect(Trial.structures[East16].lost.any() && !Pending && Piles[East16],TEXT("Eastern damage and rubble"));
        expect(open() && Piles[West17] && !Piles[West17]->bHiddenInGame,TEXT("Western rubble and breach persist"));
        Reset(game,14,false);
        expect(!open() && !Ordered && !Trial.structures[West17].lost.any(),TEXT("Same-seed restart restores wall"));
        expect(order(),TEXT("Second sortie can start"));
        Reset(game,7,true);
        expect(Trial.house.goal==East16 && !Trial.structures[East16].lost.any(),TEXT("East objective on a fresh round"));
        expect(!open() && Trial.live && !Pending && !Ordered,TEXT("Mode change cancels in-flight work"));
        expect(!Trial.busy && !Trial.orders && Trial.AirReady(0) && Trial.BarrageReady(0) &&
            Trial.AirReady(1) && Trial.BarrageReady(1),TEXT("All radios ready when the round begins"));
        expect(game.Local->state.InHome(0) && order() && Trial.busy && Trial.orders==1 &&
            Trial.AirLeft(0)==4 && Trial.WaitSeconds(0)==60 && Trial.BarrageReady(0),TEXT("One dive from spawn starts the shared air timer"));
    }
    if(Frame==Rate*24)
    {
        expect(game.Local->state.clock<RoundTime-1. && Trial.structures[West17].lost==0 && !open(),
            TEXT("Fresh bot round keeps an intact house"));
        Reset(game,14,true);
        expect(Trial.house.goal==West17 && Trial.house.owner<0,TEXT("West objective starts neutral"));
        expect(!Trial.busy && !Trial.orders && !Pending && !Ordered && Trial.AirReady(0) && Trial.AirLeft(0)==5 &&
            Trial.BarrageLeft(0)==3 && Trial.BarrageReady(0),TEXT("Reset cancels strike and restores both radios immediately"));
        Reset(game,14,false);
        expect(!Trial.live && !open() && !Trial.busy,TEXT("Return to sandbox"));
        auto& p=game.Local->state.men[0];
        p.pos={5.49,-10.52,0.};
        game.Aim={-Pi*.5,-.072};
        TestAmmo=p.ammo[Primary];
        key(EKeys::Six,true);
    }
    if(Frame==Rate*26)
    {
        expect(Trial.planting[game.Slot].ticks>0 && !Trial.chargeUsed[game.Slot] && !Trial.busy,TEXT("Still planting at two seconds"));
        key(EKeys::Six,false);
    }
    if(Frame==Rate*27)
    {
        expect(!Trial.chargeUsed[game.Slot] && !Trial.planting[game.Slot].ticks && !Trial.busy && !ShowingHands,TEXT("Release kept the charge"));
        key(EKeys::Six,true);
    }
    if(Frame==Rate*28)key(EKeys::LeftMouseButton,true);
    if(Frame==Rate*29)key(EKeys::LeftMouseButton,false);
    if(Frame==Rate*31)
    {
        expect(!Trial.chargeUsed[game.Slot] && !Trial.busy && !open() && ShowingHands,TEXT("No early fuse at four seconds"));
        expect(game.Local->state.men[0].ammo[Primary]==TestAmmo,TEXT("Cannot fire while fitting the charge"));
    }
    if(Frame==Rate*33)
    {
        key(EKeys::Six,false);
        expect(Trial.chargeUsed[game.Slot] && Trial.busy && Trial.elapsed<0 && !open() && !ShowingHands,TEXT("Separate fuse after placement"));
        Reset(game,7,true);
        expect(!Pending && !Trial.busy && !Trial.chargeUsed[game.Slot] && !Holding && !ShowingHands,
            TEXT("New round clears fuse and restores the satchel"));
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
    const int duration=Duration();
    if(Take>=18)FieldCamera(game);
    int wait=0;
#if WITH_EDITOR
    if(Take>=35 && Take<=41)TrailerCamera(game);
    if(FParse::Param(FCommandLine::Get(),TEXT("StreetClean")))game.Clean=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")))
    {
        if(!Frame)UAudioMixerBlueprintLibrary::StartRecordingOutput(&game.Owner,float(duration)+1.f);
        if(Frame==Rate*duration)
            UAudioMixerBlueprintLibrary::StopRecordingOutput(&game.Owner,EAudioRecordingExportType::WavFile,
                FString::Printf(TEXT("%s-%d"),FParse::Param(FCommandLine::Get(),TEXT("StreetCut"))?
                    TEXT("Street"):TEXT("House17"),Take),TEXT(""));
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
        if(Take==16)
        {
            const auto& end=Trial.structures[West17];
            if(!p.Alive() || end.count!=2 || !end.Gone(1,Lower) || !end.Gone(0,Lower) ||
                (!end.Gone(0,Deck) && !end.Gone(1,Deck)))
            {
                ++Faults;
                UE_LOG(LogTemp,Error,TEXT("HouseLab charges did not bring down an unsupported floor"));
            }
        }
        if(Take==14 || Take>=18)
        {
            Checks+=FString::Printf(TEXT("failures=%d\n"),Faults);
            FFileHelper::SaveStringToFile(Checks,*(Folder/TEXT("house-report.txt")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
        FPlatformMisc::RequestExitWithStatus(false,Faults?1:0);
    }
}
}
