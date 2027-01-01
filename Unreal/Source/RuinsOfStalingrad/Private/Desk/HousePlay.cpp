#include "Desk/HouseSite.h"
#include "Desk/StrikeChart.h"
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
    const auto update=[&](FStrikeView& fx)
    {
        if(fx.Ordered)fx.PlayView(game,Trial.FindStrike(fx.Serial),dt,SincePacket,Viewer);
    };
    update(*this);
    for(auto& view:ExtraViews)update(*view);
    if(game.Online)SincePacket+=dt;
}

void FStrikeView::PlayView(FGame& game,const HouseStrike* shot,double dt,double since,FVector viewer)
{
    if(!Ordered)return;
    const double passed=Printed;
    if(game.Online && shot)
    {
        // Interpolate the aircraft between 25 Hz frames. Never show a
        // breach or an impact before its authoritative collision tick.
        const double now=shot->Seconds();
        double limit=now+.04;
        const auto fence=[&](double cutoff){if(now<cutoff)limit=FMath::Min(limit,cutoff-.0001);};
        for(int k=0;k<Fall.strike.Count();++k)fence(k*Fall.strike.Gap()*TickTime);
        for(int i=0;i<Amount;++i)if(Fall.changed[i])fence(Fall.detaches[i]*TickTime);
        Clock=FMath::Max(Clock,FMath::Min(now+since,limit));
    }
    else Clock=shot?shot->Seconds()+game.Elapsed:Clock+dt;
    Printed=Clock;
    const auto plays=[&](double at){return passed<at && Clock>=at;};
    const bool pair=Fall.strike.source==Source::Pass,bag=Fall.strike.source==Source::Charge;
    const double distance=FVector::Distance(viewer,Unreal(Fall.strike.point));
    const float gain=FMath::Clamp(float(1.-(distance-9.)*.016),.38f,1.f);
    const bool artillery=Fall.strike.source==Source::Artillery;
    const bool barrage=IsBarrage(Fall.strike.source);
    if(!bag && !barrage && plays(-3.))
        game.Stage->Sound(pair || Team(Author)==1?ECue::Engines:ECue::Siren,.557f);
    if(bag && distance<8.)
        for(int n=1;n<=9;++n)if(plays(-.5*n))game.Stage->Sound(ECue::Score,.053f,1.43f);
    if(barrage)
    {
        for(int i=0;i<Fall.strike.Count();++i)
        {
            const double impact=i*Fall.strike.Gap()*TickTime;
            const auto at=Unreal(Fall.strike.At(i));
            const float pitch=(artillery?.70f:.89f)+.053f*((i*5+3)%7);
            // The distant gun reports precede the falling whistle.
            if(artillery && plays(impact-4.9))
                game.Stage->Sound(ECue::Artillery,.136f,.64f+.021f*i);
            // The rush must finish as the round lands, even when pitched
            // down. Give the first round a longer and lower warning.
            const float fallPitch=(i==0?(artillery?.64f:.82f):(artillery?.98f:1.38f))+.029f*((5*i+1)%7);
            const auto burst=at+FVector(0.,0.,.39);
            if(plays(impact-1.45/fallPitch))
                game.Stage->Sound(ECue::ShellWind,i==0?.62f:.45f,fallPitch,&burst);
            if(plays(impact))
            {
                if(artillery)game.Stage->Sound(ECue::Artillery,1.19f,.931f+.027f*((i*5+2)%7),&burst);
                else
                {
                    game.Stage->Sound(ECue::Blast,1.03f,.89f*pitch,&at);
                    game.Stage->Sound(ECue::Rupture,.29f,1.32f*pitch,&at);
                }
            }
        }
    }
    else if(pair)
    {
        constexpr float pitches[Drops]={1.18f,1.07f,1.21f,1.12f};
        for(int i=0;i<Drops;++i)if(plays(i*Interval*.02))
        {
            const double d=FVector::Distance(viewer,Unreal(Fall.strike.At(i)));
            const float volume=FMath::Clamp(float(1.-(d-9.)*.016),.38f,1.f);
            game.Stage->Sound(ECue::Rupture,.54f*volume,pitches[i]);
        }
    }
    else if(plays(0.))game.Stage->Sound(ECue::Rupture,(bag?.78f:1.21f)*gain,bag?1.19f:1.f);
    if(Fall.carriage.added)
    {
        for(int drop=0;drop<Fall.strike.Count();++drop)
        {
            const int tick=drop*Fall.strike.Gap();
            for(int i=0;i<Tram::Count;++i)if(Tram::Gone(Fall.carriage.added,i) && Fall.carriage.tick[i]==tick)
            {
                const auto at=Unreal(Tram::Pivot(i));
                if(plays(.02*tick+.12))game.Stage->Sound(ECue::Metal,.66f,.61f,&at);
                if(plays(.02*tick+.54))game.Stage->Sound(ECue::Metal,.48f,.83f,&at);
                if(plays(.02*tick+.77))game.Stage->Sound(ECue::Thud,.41f,.71f,&at);
                break;
            }
        }
    }
    if(barrage && Fall.changed.any())
    {
        if(plays(.02*Fall.last-.18))game.Stage->Sound(ECue::Cracking,.44f*gain,1.16f);
        if(plays(.02*Fall.last+.32))game.Stage->Sound(ECue::Masonry,.47f*gain,1.18f);
    }
    else if(Fall.changed.any())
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
    Show(Clock,viewer);
    // These are the actual swept projectiles, distinct from fine dust and grit.
    int j=0;
    if(shot)for(const auto& b:shot->bricks)
    {
        if(b.spent || shot->elapsed<b.launch)continue;
        const double angle=Clock*237.+b.launch*47.;
        Bricks.Set(j++,FTransform(FRotator(angle,angle*.6,angle*1.31),Unreal(b.pos),FVector(b.size)));
    }
    for(int n=j;n<LastBrick;++n)Bricks.Hide(n);
    LastBrick=j;Bricks.Flush();
    if(!shot && Clock>FMath::Max(int(Fall.last),int(Fall.strike.LastImpact()))*.02+6.1)
    {
        ClearView();
    }
}

void FHouseSite::PlaceView(FGame& game)
{
    if(External)
    {
        const auto local=[&](Vec v){return Unreal(Orient(ViewHouse,v));};
        const auto mark=Ordered?Orient(ViewHouse,Fall.strike.order):Vec{4.,-12.72,5.};
        auto focus=local({FMath::Clamp(mark.x,-12.,12.),-12.91,4.32});
        const bool rear=Ordered && mark.y<Spine;
        const bool street=Ordered && !OnBuilding(ViewHouse,Fall.strike.order);
        if(street)
        {
            const double x=FMath::Clamp(mark.x,-19.,19.);
            const double shift=mark.y>-7.?-1.:1.;
            Viewer=local({x-7.4,mark.y+shift*(Camera==2?5.6:8.),Camera==2?3.32:10.78});
            focus=local({mark.x,mark.y,.48});
        }
        else if(rear)
        {
            Viewer=local({FMath::Clamp(mark.x+(Camera==2?-8.:6.),-22.,22.),Camera==2?-31.4:-37.2,Camera==2?2.7:10.18});
            focus=local({mark.x,-22.3,3.98});
        }
        else if(Camera==2)
        {
            Viewer=local({12.1,-5.43,1.75});
            focus.Z=2.459;
        }
        else Viewer=local({-2.3,10.85,9.14});
        game.Owner.Eye=Viewer*100.;
        game.Owner.Look=(focus-Viewer).Rotation();
        game.FOV=70.f;
    }
    else Viewer=game.Owner.Eye*.01;
    FVector recoil{};
    const auto accumulate=[&](const FStrikeView& fx){
        if(!fx.Ordered)return;
        const double d=FVector::Dist(Viewer,Unreal(fx.Fall.strike.point));
        recoil+=fx.Shake*(1.-Smooth(13.,52.,d));
    };
    accumulate(*this);
    for(const auto& fx:ExtraViews)accumulate(*fx);
    game.Owner.Eye+=recoil.GetClampedToMaxSize(.23)*(100.*game.Stage->MotionScale*(External?1.:.31));
}

void FHouseSite::CrossStreet(FGame& game)
{
    // A sandbox inspection shortcut. Reposition the observer without
    // resetting either building, the troops or their equipment.
    auto& p=game.Local->state.men[game.Slot];
    if(Trial.live || Trial.busy || Holding || !p.Alive() || p.throwing || p.Climbing())return;
    const auto next=ViewHouse==West17?East16:West17;
    auto spot=Orient(next,{5.49,-2.,0.});
    if(!Site->Land->floor.CanStand(spot,FullHeight,.5))return;
    ViewHouse=next;
    Area=Valid=false;
    p.pos=spot;p.velocity={};p.support={};p.grounded=true;
    p.yaw=Orient(next,-East).Heading();p.pitch=.143;
    ++p.spawn;
    game.Aim={p.yaw,p.pitch};
    game.Controls={};
    game.Picture->Intake(game.Local->state,0);
}

void FHouseSite::CloseChart(FGame& game)
{
    Area=Valid=false;
    game.Controls={};
    game.HoldFire=.16;
    ReleaseMouse=true;
    if(game.Owner.bMenu)game.Owner.SetMenu(false);
}

void FHouseSite::PlotAir(FGame& game,APlayerController& pc,bool opening)
{
    const auto& state=game.Online?game.Picture->authority:game.Local->state;
    const auto& me=state.men[game.Slot];
    const auto tap=[&](const FKey& key){return pc.WasInputKeyJustPressed(key);};
    game.Controls={};
    game.HoldFire=.16;
    game.Roster=false;
    if(!me.Alive() || !game.FocusOK || !state.Live())
    {
        CloseChart(game);
        return;
    }
    if(opening)
    {
        Area=true;
        Hint=0.;
        MapAircraft=tap(EKeys::Nine)?Source::Artillery:tap(EKeys::Eight)?Source::Mortars:Source::Pass;
        game.Owner.SetMenu(true);
    }
    // Look and weapon input stay captured by the chart. The match clock,
    // crouch, damage and other soldiers keep running while it is open.
    if(pc.IsInputKeyDown(EKeys::LeftControl) || pc.IsInputKeyDown(EKeys::RightControl))game.Controls.held=HoldDuck;
    if(!Take)
    {
        int w=0,h=0;
        pc.GetViewportSize(w,h);
        float x=0.f,y=0.f;
        if(w>0 && h>0 && pc.GetMousePosition(x,y))
            Pointer=FStrikeChart::Cursor(w,h,x,y);
        else Pointer=FVector2D(-1.e4,-1.e4);
    }
    Valid=FStrikeChart::Read(Pointer,Spot);
    // Opening the chart with the trigger held never confirms an order.
    if(opening)return;
    if(tap(EKeys::Escape) || tap(EKeys::RightMouseButton) || tap(EKeys::M) ||
        (tap(EKeys::Seven) && MapAircraft==Source::Pass) ||
        (tap(EKeys::Eight) && MapAircraft==Source::Mortars) ||
        (tap(EKeys::Nine) && MapAircraft==Source::Artillery))
    {
        CloseChart(game);
        return;
    }
    // M also works as a reference map between calls. A rejected click
    // cannot carry over into a strike when the countdown reaches zero.
    if(Class(game.Slot)!=Leader)return;
    if(tap(EKeys::Nine)){MapAircraft=Source::Artillery;return;}
    if(tap(EKeys::Eight)){MapAircraft=Source::Mortars;return;}
    if(tap(EKeys::Five)){MapAircraft=Source::Dive;return;}
    if(tap(EKeys::Seven)){MapAircraft=Source::Pass;return;}
    if(!tap(EKeys::LeftMouseButton))return;
    const int button=FStrikeChart::Button(Pointer);
    if(button>=0){MapAircraft=FStrikeChart::Options[button];return;}
    const bool barrage=IsBarrage(MapAircraft);
    const int team=Team(game.Slot);
    if(!Valid || !(barrage?Trial.BarrageReady(team):Trial.AirReady(team)))return;
    if(game.Online)
    {
        CloseChart(game);
        game.Controls.air=MapAircraft==Source::Artillery?AirRequest::MapArtillery:
            barrage?AirRequest::MapMortars:MapAircraft==Source::Pass?AirRequest::MapPass:AirRequest::MapDive;
        game.Controls.mark=Spot;
        return;
    }
    Target order;
    if(!Plot(*Site->Land,Trial.structures,MapAircraft,Spot,order) || !Call(game,order))
    {
        CloseChart(game);
        Status=TEXT("Support unavailable");
        Hint=2.3;
    }
}

void FHouseSite::ReadControls(FGame& game,APlayerController& pc,double dt,bool enabled)
{
    const auto tap=[&](const FKey& key){return enabled && pc.WasInputKeyJustPressed(key);};
    const auto note=[&](const TCHAR* msg){Status=msg;Hint=2.3;};
    const auto& state=game.Online?game.Picture->authority:game.Local->state;
    const bool officer=Class(game.Slot)==Leader;
    if(game.Online)
    {
        Hint=Approach(Hint,0.,dt);
        game.Roster=!Area && pc.IsInputKeyDown(EKeys::Tab);
        if(!Area && tap(EKeys::Escape) && Holding)
        {
            Holding=false;
            game.Controls={};
            game.Stage->Hands.Stowing=false;
            note(TEXT("Planting stopped  /  Charge kept"));
            return;
        }
    }
    if(Area && enabled)PlotAir(game,pc,false);
    else if(enabled)
    {
        const auto& p=state.men[game.Slot];
        if(ReleaseMouse)
        {
            game.HoldFire=FMath::Max(game.HoldFire,.01);
            ReleaseMouse=pc.IsInputKeyDown(EKeys::LeftMouseButton)||pc.IsInputKeyDown(EKeys::RightMouseButton);
        }
        if(tap(EKeys::H) && !Trial.live)CrossStreet(game);
        if(tap(EKeys::V) && !Trial.live)
        {
            Camera=(Camera+1)%3;
            External=Camera!=0;
            game.Controls={};
        }
        if(External)
        {
            if(tap(EKeys::F8))game.Clean=!game.Clean;
        }
        else game.Keys(pc,dt);
        if(game.Page!=EPage::Playing || game.Guide || !state.Live())
        {
            Holding=false;
            game.Stage->Hands.Stowing=false;
            return;
        }
        if(!Trial.live && !External && !Trial.busy)
        {
            const auto aim=Direction(game.Aim.yaw,game.Aim.pitch);
            if(std::abs(aim.y)>.4)ViewHouse=SideOf(p.Eye()+aim*36.);
        }
        auto& input=game.Controls;
        input.tap&=~uint16_t(BringBarrage);
        const bool playable=!game.Roster && p.Alive() && !p.Climbing() && !p.throwing && game.FocusOK;
        const bool five=tap(EKeys::Five),six=tap(EKeys::Six),seven=tap(EKeys::Seven),battery=tap(EKeys::Eight)||tap(EKeys::Nine);
        const bool chart=tap(EKeys::M);
        const bool holding=pc.IsInputKeyDown(EKeys::Six);
        if(Holding && (!holding || !playable || External || five || seven || battery || chart))
        {
            Holding=false;
            if(!game.Online)Trial.Cancel();
            if(p.Alive())note(TEXT("Planting stopped  /  Charge kept"));
        }
        const int team=Team(game.Slot);
        const bool radioLocked=(five||seven) && !Trial.AirReady(team);
        if(chart && playable && !External)PlotAir(game,pc,true);
        else if((five||seven||battery) && !officer)note(TEXT("Only squad leaders can request support"));
        else if((battery && !Trial.BarrageReady(team)) || radioLocked)
        {
            const int wait=battery?Trial.BarrageSeconds(team):Trial.WaitSeconds(team);
            if(wait)note(*FString::Printf(TEXT("%s ready in %d:%02d    /    M  Map"),
                battery?TEXT("Guns"):TEXT("Aircraft"),wait/60,wait%60));
            else note(battery?TEXT("No barrages left this round"):TEXT("No air calls left this round"));
        }
        else if(playable)
        {
            if(seven||battery)
            {
                if(External)note(TEXT("Press V to return to first person"));
                else PlotAir(game,pc,true);
            }
            else if(six)
            {
                if(External)note(TEXT("Return to first person to place a charge"));
                else if(!HouseTrial::Carries(game.Slot))note(TEXT("Leaders and riflemen carry satchel charges"));
                else if(Trial.live && Trial.chargeUsed[game.Slot])note(TEXT("Satchel already used"));
                else if(Trial.live && state.InHome(game.Slot))note(TEXT("Leave spawn protection to plant a charge"));
                else Holding=holding;
            }
            if(Holding)
            {
                input.held&=~uint16_t(HoldTrigger|ShortLob|AimIn|Dress|Sprint);
                input.tap&=uint16_t(ToggleLow|ToggleProne|JumpPress);
                if(game.Online)input.held|=Volga::Play::FitCharge;
                game.HoldFire=.19;
            }
            else if(five && !seven && !six && !battery)
            {
                const auto aim=Direction(game.Aim.yaw,game.Aim.pitch);
                Target order;
                if(!Breakage::Select(*Site->Land,Trial.structures,Source::Dive,p.Eye(),aim,order))
                    note(TEXT("Aim at a surface or open the air map with M"));
                else if(game.Online)input.air=AirRequest::QuickDive;
                else if(!Call(game,order))note(TEXT("Air support unavailable"));
            }
        }
    }
    game.Stage->Hands.Stowing=Holding;
}

void FHouseSite::Play(FGame& game,APlayerController& pc,double dt)
{
    const bool testKeys=(Take==14 && Frame>=Rate*24) || Take==18 || Take==31 || Take==23 || Take==26 || Take==27 || Take==28 || Take==32 || Take==42;
    const bool checksPause=Take==23 || Take==26 || Take==27 || Take==28 || Take==32 || Take==42;
    if(checksPause)TestField(game);
    const auto tap=[&](const FKey& key){return (!Take||testKeys) && pc.WasInputKeyJustPressed(key);};
    const auto note=[&](const TCHAR* msg){Status=msg;Hint=2.3;};
    Hint=Approach(Hint,0.,dt);
    if(!Take || testKeys)game.Roster=!Paused && !Area && pc.IsInputKeyDown(EKeys::Tab);
    if(!Area && tap(EKeys::Escape))
    {
        if(Holding){Holding=false;Trial.Cancel();note(TEXT("Planting stopped  /  Charge kept"));return;}
        if(External){External=false;Camera=0;return;}
        Paused=!Paused;
        game.Clean=false;
        game.Controls={};
        game.Owner.SetMenu(Paused);
        game.HoldFire=.23;
        if(checksPause)Review(game);
        return;
    }
    const bool ended=game.Local->state.phase==Victory;
    if(tap(EKeys::F5)||tap(EKeys::F6)||tap(EKeys::F7)||(ended && tap(EKeys::Enter)))
    {
        const bool combat=tap(EKeys::F7)?!Trial.live:Trial.live;
        const auto next=combat||tap(EKeys::F6)?FPlatformTime::Cycles():Trial.seed;
        Reset(game,next,combat);
        return;
    }
    if(Paused)
    {
        if(tap(EKeys::Q))UKismetSystemLibrary::QuitGame(&game.Owner,&pc,EQuitPreference::Quit,false);
        if(checksPause)Review(game);
        return;
    }
    if(ended)
    {
        if(Area)CloseChart(game);
        game.Clean=false;
        if(tap(EKeys::Q))UKismetSystemLibrary::QuitGame(&game.Owner,&pc,EQuitPreference::Quit,false);
        if(checksPause)Review(game);
        return;
    }
    if(Take && !checksPause)Rehearse(game);
    if(testKeys)game.FocusOK=true;
    ReadControls(game,pc,dt,!Take || testKeys);
    game.Simulate(dt);
    if(Area && (!game.Local->state.men[game.Slot].Alive() || game.Local->state.phase==Victory))CloseChart(game);
    UpdateSounds(game,dt);
    PlacementView(game);
    PlaceView(game);
    if(Take)Review(game);
}
}
