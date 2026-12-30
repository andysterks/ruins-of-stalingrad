#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

void FHouseSite::UpdateSounds(FGame& game,double dt)
{
    if(!Ordered)return;
    const double passed=Printed;
    Clock=Trial.busy?Trial.Seconds()+game.Elapsed:Clock+dt;
    Printed=Clock;
    const auto plays=[&](double at){return passed<at && Clock>=at;};
    const bool pair=Fall.source==Source::Pair,bag=Fall.source==Source::Charge;
    const double distance=FVector::Distance(Viewer,Unreal(Fall.hit));
    const float gain=FMath::Clamp(float(1.-(distance-9.)*.016),.38f,1.f);
    if(!bag && plays(-3.))game.Stage->Sound(pair?ECue::Engines:ECue::Siren,.557f);
    if(bag && distance<8.)
        for(int n=1;n<=9;++n)if(plays(-.5*n))game.Stage->Sound(ECue::Score,.053f,1.43f);
    if(plays(0.))game.Stage->Sound(ECue::Rupture,(pair?.83f:bag?.78f:1.21f)*gain,pair?1.11f:bag?1.19f:1.f);
    if(pair && plays(Interval*.02))game.Stage->Sound(ECue::Rupture,.87f*gain,1.045f);
    if(Fall.changed)
    {
        if(plays(.22))game.Stage->Sound(ECue::Cracking,.49f*gain,bag?1.22f:.97f);
        if(plays(.49))game.Stage->Sound(ECue::Masonry,.735f*gain,bag?1.25f:1.f);
        if(!bag && plays(1.27))game.Stage->Sound(ECue::Masonry,.49f*gain,.79f);
        if(Fall.last>29)
        {
            if(plays(.02*Fall.last-.43))game.Stage->Sound(ECue::Cracking,.65f*gain,1.1f);
            if(plays(.02*Fall.last+.47))game.Stage->Sound(ECue::Masonry,.59f*gain,1.16f);
        }
    }
    Show(Clock);
    // These are the actual swept projectiles, distinct from fine dust and grit.
    int j=0;
    for(const auto& b:Trial.bricks)
    {
        if(b.spent || Trial.elapsed<b.launch)continue;
        const double angle=Clock*237.+b.launch*47.;
        Bricks.Set(j++,FTransform(FRotator(angle,angle*.6,angle*1.31),Unreal(b.pos),FVector(b.size)));
    }
    for(int n=j;n<LastBrick;++n)Bricks.Hide(n);
    LastBrick=j;Bricks.Flush();
    if(!Trial.busy && Clock>Fall.last*.02+6.1)
    {
        Ordered=false;
        Shake=FVector::ZeroVector;
    }
}

void FHouseSite::PlaceView(FGame& game)
{
    if(External)
    {
        const auto mark=Ordered?Unreal(Fall.hit):FVector(4.,-12.72,5.);
        auto focus=FVector(FMath::Clamp(mark.X,-12.,12.),-12.91,4.32);
        if(Camera==2)
        {
            Viewer=FVector(12.1,-5.43,1.75);
            focus.Z=2.459;
        }
        else Viewer=FVector(-2.3,10.85,9.14);
        game.Owner.Eye=Viewer*100.;
        game.Owner.Look=(focus-Viewer).Rotation();
        game.FOV=70.f;
    }
    else Viewer=game.Owner.Eye*.01;
    if(Ordered)
    {
        const auto d=FVector::Dist(Viewer,Unreal(Fall.hit));
        const auto intensity=game.Stage->MotionScale*(External?1.:.31)*(1.-Smooth(13.,52.,d));
        game.Owner.Eye+=Shake*(100.*intensity);
    }
}

void FHouseSite::Play(FGame& game,APlayerController& pc,double dt)
{
    const auto tap=[&](const FKey& key){return !Take && pc.WasInputKeyJustPressed(key);};
    const auto note=[&](const TCHAR* msg){Status=msg;Hint=2.3;};
    Hint=Approach(Hint,0.,dt);
    if(tap(EKeys::Escape))
    {
        if(Area){Area=false;game.HoldFire=.2;return;}
        if(External){External=false;Camera=0;return;}
        Paused=!Paused;
        game.Clean=false;
        game.Controls={};
        game.Owner.SetMenu(Paused);
        game.HoldFire=.23;
        return;
    }
    if(tap(EKeys::F5)||tap(EKeys::F6)||tap(EKeys::F7))
    {
        Reset(game,tap(EKeys::F6)?FPlatformTime::Cycles():Trial.structure.seed,
            tap(EKeys::F7)?!Trial.live:Trial.live);
        return;
    }
    if(Paused)
    {
        if(tap(EKeys::Q))UKismetSystemLibrary::QuitGame(&game.Owner,&pc,EQuitPreference::Quit,false);
        return;
    }
    const auto& state=game.Local->state;
    if(state.phase==Victory){game.Clean=false;return;}
    if(Take)Rehearse(game);
    else
    {
        const auto& p=state.men[game.Slot];
        if(tap(EKeys::V) && !Trial.live)
        {
            Camera=(Camera+1)%3;
            External=Camera!=0;
            Area=false;
            game.Controls={};
        }
        if(External)
        {
            if(tap(EKeys::F8))game.Clean=!game.Clean;
        }
        else game.Keys(pc,dt);
        auto& input=game.Controls;
        input.tap&=~uint16_t(BringBarrage);
        const bool playable=p.Alive() && !p.Climbing() && !p.throwing && game.FocusOK;
        const bool five=tap(EKeys::Five),six=tap(EKeys::Six),seven=tap(EKeys::Seven);
        if(!playable || Trial.busy)Area=false;
        if((five||six||seven)&&Trial.busy)note(TEXT("Wait for the debris to settle"));
        if(playable && !Trial.busy)
        {
            if(seven)
            {
                if(Trial.live && Trial.sortieUsed)note(TEXT("Air support already used"));
                else if(External)note(TEXT("Press V to return to the street"));
                else Area=!Area;
            }
            if(five||six)Area=false;
            if(Area||five||six)
            {
                const auto type=Area?Source::Pair:five?Source::Dive:Source::Charge;
                const auto aim=Direction(game.Aim.yaw,game.Aim.pitch);
                Valid=Breakage::Select(*Site->Land,Trial.structure,type,p.Eye(),aim,Selected);
                if(Area)
                {
                    input.held&=~uint16_t(HoldTrigger|ShortLob|AimIn);
                    input.tap&=~uint16_t(FirePress|ReleaseThrow);
                    game.HoldFire=.19;
                    if(tap(EKeys::RightMouseButton)){Area=false;Valid=false;}
                }
                if(five || six || (Area && tap(EKeys::LeftMouseButton)))
                {
                    if(Trial.live && state.InHome(game.Slot))note(TEXT("Leave spawn protection to call support"));
                    else if(six && External)note(TEXT("Return to first person to place a charge"));
                    else if(Trial.live && (six?Trial.chargeUsed:Trial.sortieUsed))
                        note(six?TEXT("Satchel already used"):TEXT("Air support already used"));
                    else if(!Valid)note(six?TEXT("Stand within 2.4 m of the front wall and aim at brickwork"):
                        TEXT("Aim at the street side of House 17"));
                    else if(!Call(game,Selected))note(TEXT("Choose another section of the house"));
                }
            }
        }
    }
    game.Simulate(dt);
    UpdateSounds(game,dt);
    PlaceView(game);
    if(Take)Review(game);
}
}
