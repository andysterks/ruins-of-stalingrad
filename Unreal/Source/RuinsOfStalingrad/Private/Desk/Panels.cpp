#include "Desk/Print.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"

namespace Dispatch
{
using namespace Paper;
void FPrint::Card(float x,float y,float w,float h,const FString& title)
{
    Rect(x,y,w,h,Base,.964f);
    Rect(x,y,w,4,Brass);
    Rect(x+36,y+88,w-72,1,Border);
    Type(title,x+36,y+28,38,Ivory,Bold);
}
void FPrint::Pause(bool exit)
{
    if(!exit && G.Picture && Controller.IsInputKeyDown(EKeys::Tab)){Roster(false);return;}
    const bool connected=G.Online.IsValid();
    const float x=CX-282,y=CY-(exit?142:265);
    Rect(0,0,W,H,Ink,.616f);
    if(exit)
    {
        Card(x,y,564,273,TEXT("Quit to desktop?"));
        Type(connected?TEXT("Your seat will be passed to a bot."):TEXT("The current session will close."),x+36,y+121,23,Silver);
        Button(x+36,y+182,230,54,TEXT("Cancel   [Esc]"),EAction::Back);
        Button(x+292,y+182,235,54,TEXT("Quit   [Enter]"),EAction::Yes,true);
        return;
    }
    Card(x,y,564,530,connected?TEXT("Match in progress"):TEXT("Paused"));
    Type(TEXT("HOLD TAB    /    K/D"),x+527,y+42,16,Silver,Mono,1,181);
    if(connected)
    {
        Type(TEXT("ROOM"),x+36,y+113,17,Fade,Label);
        Type(G.Online->Room.Code,x+119,y+105,29,Brass,Mono);
        Button(x+329,y+96,199,46,TEXT("Copy room code"),EAction::Copy);
    }
    else Type(UTF8_TO_TCHAR(Volga::Block(G.Map).name),x+36,y+111,18,Brass,Label);
    const EAction act[]={EAction::Continue,EAction::Orders,EAction::Options,EAction::Return,EAction::Quit};
    const TCHAR* titles[]={TEXT("Resume   [Esc]"),TEXT("How to play"),TEXT("Settings"),connected?TEXT("Leave room"):TEXT("End round"),TEXT("Quit to desktop")};
    for(int j=0;j<5;++j)Button(x+36,y+166+j*66,492,55,titles[j],act[j],j==0);
}
void FPrint::Preferences()
{
    Rect(0,0,W,H,Ink,.652f);
    const float x=CX-576,y=CY-362;
    Card(x,y,1152,724,TEXT("Settings"));
    const auto& p=G.Preferences;
    auto row=[&](int col,int idx,const TCHAR* title,const FString& value,EAction action,bool toggle=false)
    {
        const float a=x+37+col*558,b=y+159+idx*65;
        Type(title,a,b+12,22,Silver,Regular,0,239);
        if(toggle)Button(a+263,b+1,240,44,value,action);
        else
        {
            Button(a+263,b+1,55,44,TEXT("-"),action,false,-1);
            Type(value,a+384,b+11,22,Brass,Mono,.5f,117);
            Button(a+448,b+1,55,44,TEXT("+"),action,false,1);
        }
        Rect(a,b+55,503,1,Border,.52f);
    };
    const auto yes=[](bool on){return on?TEXT("On"):TEXT("Off");};
    const auto percent=[](int a){return FString::Printf(TEXT("%d%%"),a);};
    Type(TEXT("CONTROLS & AUDIO"),x+37,y+118,17,Brass,Label);
    Type(TEXT("DISPLAY"),x+595,y+118,17,Brass,Label);
    row(0,0,TEXT("Mouse sensitivity"),FString::Printf(TEXT("%.3f"),p.Mouse*.001),EAction::Sensitivity);
    row(0,1,TEXT("Iron sight sensitivity"),percent(p.Aim),EAction::Zoom);
    row(0,2,TEXT("Head movement"),percent(p.Effects),EAction::Effects);
    row(0,3,TEXT("Master volume"),percent(p.Volume),EAction::Volume);
    row(0,4,TEXT("Voice volume"),percent(p.Voice),EAction::VoiceLevel);
    row(0,5,TEXT("Mute squad radio"),yes(p.Muted),EAction::Mute,true);
    const auto* cfg=UGameUserSettings::GetGameUserSettings();
    const bool windowed=cfg&&cfg->GetFullscreenMode()==EWindowMode::Windowed;
    const TCHAR* presets[]={TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic")};
    row(1,0,TEXT("Graphics"),presets[p.Quality],EAction::Quality);
    row(1,1,TEXT("Display mode"),windowed?TEXT("Windowed"):TEXT("Fullscreen"),EAction::Window,true);
    row(1,2,TEXT("Frame limit"),p.Limit?FString::FromInt(p.Limit):FString(TEXT("No limit")),EAction::Cap);
    row(1,3,TEXT("Vertical sync"),yes(p.Sync),EAction::Sync,true);
    row(1,4,TEXT("Performance   [F3]"),yes(p.Stats),EAction::Stats,true);
    row(1,5,TEXT("Field hints"),yes(p.Guides),EAction::Captions,true);
    Type(TEXT("Push to talk sends microphone audio to your squad while you hold V in an online room."),x+37,y+564,21,Fade);
    Button(x+37,y+627,248,56,TEXT("Restore defaults"),EAction::Defaults);
    Button(x+870,y+627,245,56,TEXT("Done   [Esc]"),EAction::Back,true);
}
void FPrint::Instructions(bool playing)
{
    Rect(0,0,W,H,Ink,.618f);
    const float x=CX-644,y=CY-392;
    const bool houses=G.HoldMode;
    Card(x,y,1288,784,houses?TEXT("How to play Twin Houses"):TEXT("How to play Dispatch"));
    Type(houses?TEXT("HOLD AT THE BELL     /     7 MINUTES"):TEXT("FIRST TO THREE     /     7 MINUTES"),x+1250,y+39,18,Brass,Label,1.f);
    const TCHAR* holdTitles[]={TEXT("Reach"),TEXT("Capture"),TEXT("Defend")};
    const TCHAR* holdLines[3][3]={
        {TEXT("House 16 or 17 is chosen at"),TEXT("the start. Get inside the marked"),TEXT("building, upstairs or down.")},
        {TEXT("Outnumber the enemy inside for"),TEXT("eight seconds to take control."),TEXT("Even the ruins still count.")},
        {TEXT("Whoever owns the house at the"),TEXT("final bell wins. If it is neutral,"),TEXT("the next capture wins.")}
    };
    const TCHAR* titles[]={TEXT("Recover"),TEXT("Deliver"),TEXT("Regroup")};
    const TCHAR* lines[3][3]={
        {TEXT("Find the gold satchel. Move close"),TEXT("to pick it up. If the courier falls,"),TEXT("either side can recover it.")},
        {TEXT("Carry it to your blue desk. You"),TEXT("cannot sprint with it. Enemies get"),TEXT("a rough fix every four seconds.")},
        {TEXT("After 10 seconds down, return in 3."),TEXT("Use a safe relay or fall back to HQ."),TEXT("A tie goes to sudden death.")}
    };
    for(int i=0;i<3;++i)
    {
        const float a=x+37+i*410;
        Type(FString::Printf(TEXT("0%d"),i+1),a,y+120,24,Brass,Mono);
        Type(houses?holdTitles[i]:titles[i],a+49,y+111,34,Ivory,Bold);
        for(int j=0;j<3;++j) Type(houses?holdLines[i][j]:lines[i][j],a,y+164+j*27,22,Silver,Regular,0.f,379);
    }
    Rect(x+37,y+265,1214,1,Border);
    const TCHAR* items[][2]={
        {TEXT("W A S D"),TEXT("Move")},{TEXT("Shift"),TEXT("Sprint forward")},
        {TEXT("C / Ctrl"),TEXT("Crouch toggle / hold")},{TEXT("Z"),TEXT("Go prone or stand")},
        {TEXT("Space"),TEXT("Jump or vault forward")},{TEXT("Q / E"),TEXT("Lean left / right")},
        {TEXT("F"),TEXT("Hold still to dress a wound")},{TEXT("Space"),TEXT("Choose spawn while down")},
        {TEXT("LMB"),TEXT("Fire")},{TEXT("RMB"),TEXT("Aim down sights")},
        {TEXT("Aim + Shift"),TEXT("Steady your weapon")},{TEXT("R"),TEXT("Reload")},
        {TEXT("1 / 2 / G"),TEXT("Primary / pistol / grenade")},{TEXT("Wheel"),TEXT("Scroll or click to cycle")},
        {TEXT("Hold LMB"),TEXT("Release to throw grenade")},{TEXT("Hold RMB"),TEXT("Release for a short toss")},
        {TEXT("X"),TEXT("Mark your aim for allies")},{TEXT("M / Tab"),TEXT("Map / hold for scoreboard")},
        {TEXT("V / F10"),TEXT("Squad talk / mute radio")},{TEXT("B"),TEXT("Place or reclaim relay")},
        {TEXT("4 + LMB"),TEXT("Call smoke for 35 supply")},{houses?TEXT("5/7/8/9"):TEXT("5 + LMB"),houses?TEXT("Dive / run / mortar / artillery"):TEXT("Call mortars for 90 supply")},
        {TEXT("H / F8"),TEXT("This guide / hide HUD")},{TEXT("Esc"),TEXT("Match menu")}
    };
    for(int i=0;i<24;++i)
    {
        const float a=x+37+i/8*410,b=y+290+i%8*37;
        Type(items[i][0],a,b,19,Brass,Mono,0,117);
        Type(items[i][1],a+134,b,21,Ivory,Regular,0,245);
    }
    Rect(x+37,y+602,1214,1,Border);
    Type(TEXT("SQUAD LEAD"),x+37,y+632,17,Brass,Label);
    Type(houses?TEXT("M   Support map. Three air calls 90 s apart. Choose one barrage, mortars or artillery."):TEXT("A field relay has three uses. Enemy sightlines jam it. Gunfire and blasts destroy it."),x+37,y+661,21,Silver,Regular,0,935);
    Type(houses?TEXT("Leaders and riflemen can hold 6 for five seconds to plant a satchel. Move away before it blows."):TEXT("Earn supply by fighting and delivering. Place smoke or one mortar barrage per round in open ground."),x+37,y+691,21,Silver,Regular,0,942);
    if(playing)Type(TEXT("[H]   BACK"),x+1246,y+674,20,Brass,Label,1.f);
    else Button(x+1025,y+654,222,58,TEXT("Back   [Esc]"),EAction::Back,true);
}
void FPrint::Voice()
{
    if(!G.Online)return;
    const bool muted=G.Radio.Muted;
    const float x=W-X-68;
    float y=G.Page==EPage::Playing?Y+252:Y+134;
    const auto line=[&](const FString& text,uint32 ink,bool on,float level)
    {
        Rect(x-228,y,228,36,Ink,.871f);
        Bars(x-204,y+18,ink,on,level);
        Type(text,x-11,y+9,18,ink,Mono,1.f,177);
        y+=39.f;
    };
    if(muted)line(TEXT("RADIO OFF  [F10]"),Soft,false,0);
    if(G.Radio.NoMic)line(TEXT("NO MICROPHONE"),Low,false,0);
    if(G.Radio.Talking)line(TEXT("TRANSMITTING"),Ally,true,FMath::Clamp(.42f+G.Radio.Level,.42f,1.48f));
    for(int i=0;i<Volga::Play::Players;++i)
    {
        if(!muted&&G.Radio.Speaking(i))line(G.DisplayName(i).ToUpper(),Ally,true,1.f);
    }
}
void FPrint::Notice()
{
    if(G.Notice<=0.||G.Note.IsEmpty())return;
    const float a=FMath::Min(1.f,float(G.Notice)*4.f);
    const float w=FMath::Clamp(11.f*G.Note.Len()+90.f,328.f,816.f);
    const float y=H-73;
    Rect(CX-w*.5f,y,w,52,Base,.968f*a);
    Rect(CX-w*.5f,y,4,52,Brass,a);
    Type(G.Note,CX,y+13,23,Ivory,Bold,.5f,w-30,a);
}
void FPrint::Stats()
{
    const auto& client=G.Online;
    const float frame=G.Owner.FrameMs;
    FString numbers=FString::Printf(TEXT("%3d FPS   %4.1f ms"),FMath::RoundToInt(1000.f/FMath::Max(.01f,frame)),frame);
    if(client&&client->Ready())
        numbers+=FString::Printf(TEXT("   %d ms RTT   %.1f kB/s"),FMath::RoundToInt32(client->PingMs),client->ReceivedRate*.001);
    const float w=FMath::Max(177.f,10.55f*numbers.Len()+19);
    Rect(W-7-w,4,w,27,Ink,.887f);
    Type(numbers,W-16,8,17,frame>29.f?Brass:Ally,Mono,1.f,w-12.f);
}
}
