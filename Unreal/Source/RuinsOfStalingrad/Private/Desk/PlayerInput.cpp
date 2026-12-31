#include "Desk/DispatchGame.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/App.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
namespace
{
constexpr TCHAR Section[]=TEXT("Dispatch.Player");
int ReadNumber(const TCHAR* key,int value,int lo,int hi)
{
    GConfig->GetInt(Section,key,value,GGameUserSettingsIni);
    return FMath::Clamp(value,lo,hi);
}
}
void FSettings::Read()
{
    if(FApp::IsUnattended())return;
    FString input;
    GConfig->GetString(Section,TEXT("CallSign"),input,GGameUserSettingsIni);
    Tag.Reset();
    for(TCHAR c:input.ToUpper())
        if(Wire::TagLetter(c)&&Tag.Len()<Wire::TagLength)Tag.AppendChar(c);
    Volume=ReadNumber(TEXT("EffectsLevel"),Volume,0,100);
    Mouse=ReadNumber(TEXT("Sensitivity"),Mouse,25,300);
    Voice=ReadNumber(TEXT("VoiceLevel"),Voice,0,150);
    Aim=ReadNumber(TEXT("Aiming"),Aim,20,100);
    Effects=ReadNumber(TEXT("Motion"),Effects,0,100);
    Limit=ReadNumber(TEXT("Limit"),Limit,0,240);
    Quality=ReadNumber(TEXT("Graphics"),Quality,0,3);
    GConfig->GetBool(Section,TEXT("Mute"),Muted,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Stats"),Stats,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Sync"),Sync,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("Hints"),Guides,GGameUserSettingsIni);
}
void FSettings::Apply(ARuinsWalker& owner,bool write)
{
    owner.Sensitivity=float(Mouse)*.001f;
    owner.bShowFPS=Stats;
    FApp::SetVolumeMultiplier(Volume*.01f);
    if(FApp::IsUnattended())return;
    if(auto* cfg=UGameUserSettings::GetGameUserSettings())
    {
        cfg->SetFrameRateLimit(float(Limit));
        cfg->SetVSyncEnabled(Sync);
        const int preset=FMath::Clamp(Quality,0,3);
        cfg->SetViewDistanceQuality(FMath::Max(2,preset));
        cfg->SetShadowQuality(preset);
        cfg->SetPostProcessingQuality(preset);
        cfg->SetVisualEffectQuality(preset);
        cfg->SetAntiAliasingQuality(FMath::Max(preset,2));
        cfg->ApplyNonResolutionSettings();
    }
    if(!write)return;
    for(const auto& pair:{TPair<const TCHAR*,int>{TEXT("EffectsLevel"),Volume},{TEXT("VoiceLevel"),Voice},{TEXT("Sensitivity"),Mouse},
        {TEXT("Aiming"),Aim},{TEXT("Motion"),Effects},{TEXT("Limit"),Limit},{TEXT("Graphics"),Quality}})
        GConfig->SetInt(Section,pair.Key,pair.Value,GGameUserSettingsIni);
    GConfig->SetString(Section,TEXT("CallSign"),*Tag,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Mute"),Muted,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Stats"),Stats,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Sync"),Sync,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("Hints"),Guides,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void FGame::Settings(EAction which,int delta)
{
    using A=EAction;
    auto& p=Preferences;
    switch(which)
    {
    case A::Volume:p.Volume=FMath::Clamp(p.Volume+delta*5,0,100);break;
    case A::VoiceLevel:p.Voice=FMath::Clamp(p.Voice+delta*10,0,150);break;
    case A::Sensitivity:p.Mouse=FMath::Clamp(p.Mouse+delta*5,25,300);break;
    case A::Zoom:p.Aim=FMath::Clamp(p.Aim+delta*4,20,100);break;
    case A::Effects:p.Effects=FMath::Clamp(p.Effects+delta*10,0,100);break;
    case A::Mute:p.Muted=!p.Muted;break;
    case A::Stats:p.Stats=!p.Stats;break;
    case A::Sync:p.Sync=!p.Sync;break;
    case A::Captions:p.Guides=!p.Guides;break;
    case A::Defaults:
    {
        const auto keep=p.Tag;p={};p.Tag=keep;break;
    }
    case A::Window:
        if(!FApp::IsUnattended())if(auto* cfg=UGameUserSettings::GetGameUserSettings())
        {
            const bool full=cfg->GetFullscreenMode()!=EWindowMode::Windowed;
            const auto desktop=cfg->GetDesktopResolution();
            cfg->SetScreenResolution(full?FIntPoint(FMath::Min(1600,desktop.X*4/5),FMath::Min(900,desktop.Y*4/5)):desktop);
            cfg->SetFullscreenMode(full?EWindowMode::Windowed:EWindowMode::WindowedFullscreen);
            cfg->ApplyResolutionSettings(false);
            cfg->ConfirmVideoMode();
            cfg->SaveSettings();
        }
        break;
    case A::Quality:p.Quality=FMath::Clamp(p.Quality+delta,0,3);break;
    case A::Cap:
    {
        constexpr int rates[]={30,45,60,75,90,120,144,165,240,0};
        int i=0;
        while(i<9 && p.Limit!=rates[i])++i;
        p.Limit=rates[(i+10+delta)%10];break;
    }
    default:return;
    }
    if(p.Muted!=Radio.Muted)Radio.ToggleMute();
    Radio.Volume=p.Voice*.01f;
    p.Apply(Owner,true);
}
void FGame::Enlist(APlayerController& pc)
{
    const auto tap=[&](const FKey& k){return pc.WasInputKeyJustPressed(k);};
    if(tap(EKeys::F2) && (Page==EPage::Join||Page==EPage::Host||Page==EPage::Front))
    {
        Act(EAction::Name);return;
    }
    if(Page==EPage::Tag)
    {
        if(tap(EKeys::BackSpace)&&!Draft.IsEmpty())Draft.LeftChopInline(1);
        if(tap(EKeys::Delete))Draft.Reset();
        const FKey row[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        const FKey pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        for(int j=0;j<10;++j)
            if(Draft.Len()<Wire::TagLength && (tap(row[j])||tap(pad[j])))Draft.AppendChar(TCHAR('0'+j));
        for(TCHAR c='A';c<='Z'&&Draft.Len()<Wire::TagLength;++c)
            if(tap(FKey(*FString::Chr(c))))Draft.AppendChar(c);
    }
    else if(Page==EPage::Join)
    {
        if(tap(EKeys::BackSpace))
        {
            if(!Entry.IsEmpty())Entry.LeftChopInline(1);
            Notice=0.;
        }
        if(tap(EKeys::Delete)){Entry.Reset();Notice=0.;}
        const bool ctrl=pc.IsInputKeyDown(EKeys::LeftControl)||pc.IsInputKeyDown(EKeys::RightControl);
        if(ctrl)
        {
            if(tap(EKeys::V))PasteCode();
            return;
        }
        static const FKey row[]={EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        static const FKey pad[]={EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        for(int i=0;i<8;++i)
            if(Entry.Len()<6&&(tap(row[i])||tap(pad[i]))){Entry.AppendChar(TCHAR('2'+i));Notice=0.;}
        for(const TCHAR c:FString(TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ")))
        {
            if(Entry.Len()<6&&tap(FKey(*FString::Chr(c)))){Entry.AppendChar(c);Notice=0.;}
        }
    }
    else if(Page==EPage::Front)
    {
        if(tap(EKeys::Up)||tap(EKeys::W))Choice=(Choice+7)%8;
        if(tap(EKeys::Down)||tap(EKeys::S))Choice=(Choice+1)%8;
        if(tap(EKeys::One)){Act(EAction::Solo);return;}
        if(tap(EKeys::Two)){Act(EAction::Private);return;}
        if(tap(EKeys::Three)){Act(EAction::Join);return;}
        if(tap(EKeys::Four)){Act(EAction::Range);return;}
        if(tap(EKeys::Five)){Act(EAction::Houses);return;}
    }
    else if(Page==EPage::Solo||Page==EPage::Host||Page==EPage::Room)
    {
        if(Page==EPage::Host && tap(EKeys::T))Act(EAction::Mode,HoldMode?0:1);
        if(tap(EKeys::Left))Act(EAction::MapPrev);
        if(tap(EKeys::Right))Act(EAction::MapNext);
        if(tap(EKeys::Tab))Pick(Slot^1);
        if(tap(EKeys::Up)||tap(EKeys::W))Pick((Slot+Players-2)%Players);
        if(tap(EKeys::Down)||tap(EKeys::S))Pick((Slot+2)%Players);
        const FKey num[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        for(int i=0;i<Players;++i) if(tap(num[i]))Pick(i);
        if(tap(EKeys::C))CopyCode();
    }
    if(tap(EKeys::Enter))Act(EAction::Confirm);
}
void FGame::Keys(APlayerController& pc,double dt)
{
    const auto tap=[&](const FKey& k){return pc.WasInputKeyJustPressed(k);};
    const auto held=[&](const FKey& k){return pc.IsInputKeyDown(k);};
    const auto axis=[&](const FKey& a,const FKey& b){return double(held(a))-double(held(b));};
    if(tap(EKeys::F10))Settings(EAction::Mute,0);
    if(tap(EKeys::F3))Settings(EAction::Stats,0);
    if(tap(EKeys::Escape)){Act(EAction::Back);return;}
    if(Page!=EPage::Playing){Enlist(pc);return;}
    if(!Owner.Site->House || Online)
    {
        if(tap(EKeys::F1)||tap(EKeys::H)){Guide=!Guide;MapOpen=false;Clean=false;}
        if(!Owner.Site->House && tap(EKeys::M)){MapOpen=!MapOpen;Guide=false;Clean=false;}
        Roster=held(EKeys::Tab);
    }
    if(tap(EKeys::F8)) Clean=!Clean;
    if(Roster && tap(EKeys::C))CopyCode();
    if(tap(EKeys::Equals)||tap(EKeys::Add))Settings(EAction::Sensitivity,1);
    if(tap(EKeys::Hyphen)||tap(EKeys::Subtract))Settings(EAction::Sensitivity,-1);
    const bool restricted=MapOpen||Guide||Roster||!FocusOK||!Picture||!Picture->started;
    const bool shift=held(EKeys::LeftShift)||held(EKeys::RightShift);
    const bool hold=held(EKeys::LeftControl)||held(EKeys::RightControl);
    const bool crouch=!restricted&&tap(EKeys::C),prone=!restricted&&tap(EKeys::Z);
    const bool sprint=Owner.SprintRequested(shift,crouch||prone,hold);
    if(restricted)
    {
        Controls={};
        // A glance at the map or roster shouldn't leave you standing in
        // the street. Full menus and loss of focus still stop all motion.
        if((MapOpen||Roster) && !Guide && FocusOK && Picture && Picture->started)
        {
            Controls.forward=axis(EKeys::W,EKeys::S);
            Controls.strafe=axis(EKeys::D,EKeys::A);
            if(sprint)Controls.held|=Sprint;
            if(hold)Controls.held|=HoldDuck;
        }
        HoldFire=.083;
        return;
    }
    const auto& p=Picture->display.men[Slot];
    if(p.Alive())
    {
        double x=0.,y=0.;
        pc.GetInputMouseDelta(x,y);
        const double k=Owner.Sensitivity*(1.-p.aim*(1.-Preferences.Aim*.01));
        Aim.yaw=Wrap(Aim.yaw+(x*k+axis(EKeys::Right,EKeys::Left)*dt*88.)*Deg);
        Aim.pitch=Clamp(Aim.pitch+(y*k+axis(EKeys::Up,EKeys::Down)*dt*67.)*Deg,-1.492,1.492);
    }
    auto& cmd=Controls;
    cmd.forward=axis(EKeys::W,EKeys::S);
    cmd.strafe=axis(EKeys::D,EKeys::A);
    const bool pendingShort=cmd.Press(FirePress)&&cmd.Down(ShortLob);
    cmd.held=0;
    const bool lh=held(EKeys::LeftMouseButton),rh=held(EKeys::RightMouseButton);
    if(HoldFire<=0.)
    {
        if(lh)cmd.held|=HoldTrigger;
        if(p.kit==Bomb && (rh||pendingShort||tap(EKeys::RightMouseButton)))cmd.held|=ShortLob;
        else if(rh)cmd.held|=AimIn;
        if(tap(EKeys::LeftMouseButton) || (p.kit==Bomb&&tap(EKeys::RightMouseButton)))cmd.tap|=FirePress;
        if(!lh&&!rh && (pc.WasInputKeyJustReleased(EKeys::LeftMouseButton) ||
            pc.WasInputKeyJustReleased(EKeys::RightMouseButton)))cmd.tap|=ReleaseThrow;
    }
    // Aiming uses the same key for steadying without requesting a run.
    if(sprint || (shift && cmd.Down(AimIn) && p.kit<=Secondary))cmd.held|=Sprint;
    if(hold)cmd.held|=HoldDuck;
    if(held(EKeys::Q))cmd.held|=LeanLeft;
    if(held(EKeys::E))cmd.held|=LeanRight;
    if(held(EKeys::F))cmd.held|=Dress;
    if(tap(EKeys::SpaceBar))cmd.tap|=p.Alive()?JumpPress:SpawnPress;
    if(prone)cmd.tap|=ToggleProne;
    if(crouch)cmd.tap|=ToggleLow;
    if(tap(EKeys::R))cmd.tap|=LoadPress;
    if(tap(EKeys::B))cmd.tap|=RelayPress;
    if(tap(EKeys::X))cmd.tap|=MarkPress;
    if(tap(EKeys::G) || tap(EKeys::Three))cmd.tap|=BringFrag;
    if(tap(EKeys::One))cmd.tap|=BringPrimary;
    if(tap(EKeys::Two))cmd.tap|=BringSidearm;
    if(tap(EKeys::Four))cmd.tap|=BringSmoke;
    if(!Owner.Site->House && tap(EKeys::Five))cmd.tap|=BringBarrage;
    if(tap(EKeys::MouseScrollDown)||tap(EKeys::MiddleMouseButton))cmd.tap|=NextKit;
    if(tap(EKeys::MouseScrollUp))cmd.tap|=PreviousKit;
}
}
