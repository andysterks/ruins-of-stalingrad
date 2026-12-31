#include "Desk/DispatchTest.h"
#include "Desk/HouseSite.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

// Drive the normal player controller starting at the title screen.
// No hardware cursor, clipboard, network, microphone or settings changes.
// This course uses 60 FPS to time the held inputs in the packaged build.
namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
static void SendTrialKey(APlayerController& pc,const FKey& k,bool down)
{
    pc.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,
        down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
}
// Use the public title screen, including leaving a pending demolition,
// reopening the sandbox, checking the host screen and redeploying.
void FDispatchTest::Transit()
{
    auto& pc=*CastChecked<APlayerController>(G.Owner.GetController());
    G.FocusOK=true;
    if(!G.Owner.Site->House)G.Keys(pc,1.f/60.f);
    auto* site=G.Owner.Site->House.Get();
    const auto press=[&](const FKey& k,int step)
    {
        if(Step==step)SendTrialKey(pc,k,true);
        if(Step==step+2)SendTrialKey(pc,k,false);
    };
    press(EKeys::Enter,21);
    press(EKeys::Five,43);
    press(EKeys::M,48);
    press(EKeys::Nine,53);
    press(EKeys::LeftMouseButton,56);
    press(EKeys::Escape,66);
    press(EKeys::Five,80);
    press(EKeys::Escape,100);
    press(EKeys::F1,122);
    press(EKeys::Up,135);
    for(int i=0;i<4;++i)press(EKeys::Down,140+i*4);
    press(EKeys::Enter,165);
    press(EKeys::Escape,190);
    press(EKeys::F1,199);
    press(EKeys::Two,216);
    press(EKeys::T,222);
    press(EKeys::Left,226);
    press(EKeys::Right,230);
    press(EKeys::Six,234);
    press(EKeys::Escape,244);
    press(EKeys::One,254);
    press(EKeys::Escape,269);
    press(EKeys::F1,276);
    press(EKeys::Four,288);
    switch(Step)
    {
    case 16:Expect(G.Page==EPage::Front && !site && G.HoldMode && G.Map==Tenements && G.Choice==0,TEXT("Twin Houses main menu"));Photo();break;
    case 41:Expect(site && site->Trial.live && G.Local && G.Stage && G.Slot==0 && G.Local->humans==1 &&
        site->Trial.AirLeft(0)==5 && site->Trial.BarrageLeft(0)==3 && !site->Trial.orders,TEXT("Enter starts capture and hold with five bots"));Photo();break;
    case 60:Expect(site && site->Area && G.Owner.bMenu && !site->Trial.orders && !site->Trial.AirReady(0) &&
        !site->Trial.BarrageReady(0),TEXT("Chart available, both orders blocked during warmup"));Photo();break;
    case 73:Expect(site && !site->Area && !site->Paused && !G.Owner.bMenu,TEXT("Resume after cancel"));
        if(site && G.Local)
        {
            G.Local->Attendance(63);
            for(int i=0;i<60*TickRate;++i)G.Local->Advance({},&site->Trial);
            G.Picture->Intake(G.Local->state,0);
            G.Local->Attendance(1);
        }
        G.Aim.pitch=-.4;break;
    case 92:Expect(site && site->Trial.busy && site->Trial.orders==1,TEXT("Stuka on the way"));break;
    case 117:Expect(site && site->Paused,TEXT("Pause during pending air order"));Photo();break;
    case 133:Expect(!site && G.Page==EPage::Front && !G.Local && !G.Stage && G.Owner.bMenu,
        TEXT("Return from active air mission"));Photo();break;
    case 160:Expect(G.Choice==3,TEXT("Keyboard wraps to demolition sandbox"));Photo();break;
    case 182:Expect(site && !site->Paused && !site->Trial.live && !site->Trial.busy && site->Trial.AirReady(0) && site->Trial.BarrageReady(0) &&
        site->Trial.structures[0].lost.none() && site->Trial.structures[1].lost.none(),
        TEXT("Reopen with fresh walls and air calls"));break;
    case 210:Expect(!site && G.Page==EPage::Front,TEXT("Second return to main menu"));break;
    case 241:Expect(!site && !G.Local && G.Page==EPage::Host && G.Slot==5 &&
        G.HoldMode && G.Map==Tenements,TEXT("Host locks Twin Houses and allows kit choice"));Photo();break;
    case 263:Expect(site && G.Local && G.Picture && site->Trial.live && G.Slot==0 && G.Map==Tenements &&
        site->Trial.AirLeft(0)==5 && site->Trial.BarrageLeft(0)==3 && !site->Trial.AirReady(0) &&
        site->Trial.structures[0].lost.none() && site->Trial.structures[1].lost.none(),
        TEXT("1 starts a fresh round with full stocks and warmup"));Photo();break;
    case 301:Expect(site && G.HoldMode && !site->Trial.live && site->Trial.AirReady(0) &&
        site->Trial.BarrageReady(0),TEXT("4 opens unlimited Twin Houses sandbox"));Photo();break;
    case 307:Finish();break;
    }
}

void FDispatchTest::StanceKeys()
{
    // Run through the real controller while the short peer drill follows
    // its route. Wait for the server to confirm each settled stance.
    auto& pc=*CastChecked<APlayerController>(G.Owner.GetController());
    const auto& me=G.Picture->authority.men[G.Slot];
    G.FocusOK=true;
    G.Keys(pc,1.f/60.f);
    switch(StanceStep)
    {
    case 0:SendTrialKey(pc,EKeys::W,true);SendTrialKey(pc,EKeys::LeftShift,true);break;
    case 1:
        if(!me.running || me.velocity.FlatSq()<5.)return;
        SendTrialKey(pc,EKeys::C,true);break;
    case 2:SendTrialKey(pc,EKeys::C,false);break;
    case 3:
        if(!me.Low() || me.running || me.height>LowHeight+.01)return;
        SendTrialKey(pc,EKeys::Z,true);break;
    case 4:SendTrialKey(pc,EKeys::Z,false);break;
    case 5:
        if(!me.Down() || me.height>FlatHeight+.01)return;
        SendTrialKey(pc,EKeys::LeftShift,false);break;
    case 6:SendTrialKey(pc,EKeys::LeftShift,true);break;
    case 7:
        if(!me.running || !me.Alive())return;
        SendTrialKey(pc,EKeys::LeftShift,false);SendTrialKey(pc,EKeys::W,false);break;
    }
    ++StanceStep;
}
void FDispatchTest::Keyboard()
{
    auto& pc=*CastChecked<APlayerController>(G.Owner.GetController());
    const auto key=[&pc](const FKey& k,bool down)
    {
        SendTrialKey(pc,k,down);
    };
    const auto press=[&](const FKey& k,int at,int duration=2)
    {
        if(Step==at)key(k,true);
        if(Step==at+duration)key(k,false);
    };
    // The offscreen viewport is intentionally unfocused. This is the only
    // simulated piece of the platform input path, as in the range trial.
    G.FocusOK=true;
    if(!G.OnRange())G.Keys(pc,1.f/60.f);
    if(Step<197)
    {
        press(EKeys::F2,2);press(EKeys::D,5);press(EKeys::Seven,8);press(EKeys::Enter,13);
        press(EKeys::Three,17);
        press(EKeys::N,23);press(EKeys::Two,26);press(EKeys::K,29);
        press(EKeys::M,32);press(EKeys::H,35);press(EKeys::Seven,38);
        press(EKeys::BackSpace,44);press(EKeys::Delete,47);
        press(EKeys::Escape,52);
        // The legacy range and courier drills are only reachable inside this test.
        if(Step==60)G.Act(EAction::Range);
        press(EKeys::W,78,27);
        press(EKeys::T,89);
        press(EKeys::Escape,108);press(EKeys::Q,116);
        if(Step==128)G.Act(EAction::Solo);
        press(EKeys::Right,136);
        press(EKeys::One,143);
        press(EKeys::Enter,152);
        switch(Step)
        {
        case 11:Expect(G.Page==EPage::Tag&&G.Draft==TEXT("D7"),TEXT("F2 edits call sign"));Photo();break;
        case 16:
            Expect(G.Preferences.Tag==TEXT("D7")&&G.Page==EPage::Front,TEXT("Save call sign"));
            Expect(pc.GetWorld()->GetGameViewport()->EngineShowFlags.Lighting,TEXT("Changing a call sign preserves lighting"));
            break;
        case 42:Expect(G.Page==EPage::Join && G.Entry==TEXT("N2KMH7"),TEXT("Join handles letters and numbers"));Photo();break;
        case 50:Expect(G.Entry.IsEmpty(),TEXT("Clear room entry"));break;
        case 74:
            Expect(G.OnRange() && !G.Owner.bMenu && G.Owner.GetCharacterMovement()->IsMovingOnGround(),TEXT("Range restores walking"));
            StartSpot=Metres(G.Owner.Feet()*.01);break;
        case 103:
            Expect((Metres(G.Owner.Feet()*.01)-StartSpot).FlatSq()>.273 && G.Owner.bThirdPerson,TEXT("Walk in third person on range"));Photo();break;
        case 123:Expect(G.Page==EPage::Front&&G.Owner.bMenu&&!G.Owner.bThirdPerson,TEXT("Return from range"));break;
        case 150:Expect(G.Page==EPage::Solo&&G.Map==1&&G.Slot==0,TEXT("Select map and role"));Photo();break;
        case 172:
            Expect(G.Page==EPage::Playing&&G.Local&&G.Map==1&&G.Slot==0&&!G.Owner.bMenu&&!G.Owner.bThirdPerson,TEXT("Enter starts first person"));
            if(!G.Local || G.Slot!=0){Finish();return;}
            Position();break;
        case 186:Photo();break;
        }
        return;
    }
    if(!G.Local){Expect(false,TEXT("Local simulation stopped"));Finish();return;}
    const auto& state=G.Local->state;
    const auto& p=state.men[0];
    press(EKeys::RightMouseButton,203,87);
    press(EKeys::LeftShift,206,83);
    press(EKeys::X,245);
    press(EKeys::LeftMouseButton,252,27);
    press(EKeys::R,296);
    press(EKeys::MiddleMouseButton,453);
    press(EKeys::MouseScrollDown,488);
    press(EKeys::MouseScrollUp,528);
    press(EKeys::G,563);
    press(EKeys::One,596);
    press(EKeys::W,607,56);
    press(EKeys::LeftShift,607,85);
    press(EKeys::C,637);
    press(EKeys::Z,662);
    press(EKeys::RightMouseButton,668,18);
    press(EKeys::LeftShift,702,48);
    press(EKeys::W,702,51);
    press(EKeys::SpaceBar,764);
    press(EKeys::E,831,25);
    press(EKeys::W,855,18);
    press(EKeys::M,860);
    press(EKeys::Escape,879);
    press(EKeys::Tab,888,18);press(EKeys::S,890,12);
    press(EKeys::Escape,911);press(EKeys::Enter,942);
    press(EKeys::H,959);
    press(EKeys::H,974);
    press(EKeys::G,1003);press(EKeys::RightMouseButton,1025,1);
    if(Step==981)pc.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,
                130.f,1.f/60.f,1,FPlatformTime::Cycles64()));
    switch(Step)
    {
    case 239:Expect(p.steady&&p.aim>.94,TEXT("Right mouse and Shift steady the sight"));Photo();break;
    case 250:Expect(state.teams[0].ping.duration>0.,TEXT("X marks in world"));break;
    case 288:Expect(p.ammo[0]<32&&!state.men[1].Alive(),TEXT("Left click fires and hits"));Photo();break;
    case 306:Expect(p.load>0.,TEXT("R reloads"));break;
    case 450:Expect(p.ammo[0]==32&&!p.load,TEXT("Reload completes"));break;
    case 480:Expect(p.kit==Secondary,TEXT("Middle click to pistol"));break;
    case 520:Expect(p.kit==Bomb,TEXT("Scroll forward to grenade"));Photo();break;
    case 557:Expect(p.kit==Secondary,TEXT("Scroll back to pistol"));break;
    case 593:Expect(p.kit==Bomb,TEXT("G selects grenade"));break;
    case 633:
        Expect(p.kit==Primary,TEXT("1 selects primary"));
        Expect(p.running && p.velocity.FlatSq()>9.,TEXT("Running with W and Shift before stance change"));break;
    case 658:
        Expect(p.Low()&&!p.running&&p.velocity.FlatSq()<3. && p.velocity.FlatSq()>.5,
            TEXT("C interrupts sprint and stays crouched with W and Shift held"));break;
    case 683:Expect(p.Down()&&p.steady,TEXT("Shift steadies the sights after going prone"));break;
    case 691:Expect(p.Down()&&!p.running,TEXT("Lowering sights with Shift held preserves prone"));break;
    case 700:Expect(p.Down()&&p.height<=FlatHeight+.012,TEXT("Z settles prone"));Photo();break;
    case 743:Expect(p.running&&(p.pos-StartSpot).FlatSq()>.8,TEXT("Shift opens stance and accelerates"));break;
    case 778:Expect(!p.grounded,TEXT("Space jumps"));Photo();break;
    case 850:Expect(p.lean>.6,TEXT("E leans right"));break;
    case 868:Expect(G.MapOpen && G.Controls.forward>0.,TEXT("Read the map while advancing"));break;
    case 871:Expect(G.MapOpen,TEXT("M opens map"));Photo();break;
    case 886:Expect(!G.MapOpen&&G.Page==EPage::Playing,TEXT("Escape closes map"));break;
    case 896:Expect(G.Roster && G.Controls.forward<0.,TEXT("Check scores without stopping movement"));break;
    case 899:Expect(G.Roster,TEXT("Tab shows squad score"));break;
    case 921:Expect(G.Page==EPage::Break,TEXT("Escape pauses"));Tick=state.tick;break;
    case 939:Expect(state.tick==Tick,TEXT("Offline simulation paused"));break;
    case 955:Expect(G.Page==EPage::Playing&&state.tick>Tick,TEXT("Enter resumes"));break;
    case 969:Expect(G.Guide,TEXT("H shows controls"));break;
    case 995:Expect(FMath::Abs(Wrap(G.Aim.yaw-ViewYaw))>.025,TEXT("Mouse turns the camera"));Photo();break;
    case 1023:Expect(p.kit==Bomb && p.change==0.,TEXT("Grenade drawn for underhand throw"));Photo();break;
    case 1031:Expect(p.Releasing() && p.underhand && p.ammo[2]==1,TEXT("Short right mouse click tosses one grenade"));Photo();break;
    case 1042:Photo();break;
    case 1076:Expect(p.kit==Primary && !p.change && !p.Releasing(),TEXT("Return to primary after the toss"));Photo();break;
    case 1085:Finish();break;
    }
}
}
