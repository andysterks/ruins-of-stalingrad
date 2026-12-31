#pragma once
#include "Desk/FieldScene.h"
#include "Desk/SquadVoice.h"
#include "Play/Match.h"

class UCanvas;
class UFont;

namespace Dispatch
{
enum class EPage { Front, Solo, Host, Join, Wait, Room, Playing, Options, Orders, Finished, Range, Break, Exit, Tag };
enum class EAction
{
    None, Solo, Private, Join, Range, Houses, Sandbox, Options, Orders, Quit, Yes, Back, Confirm, Paste, Copy,
    Mode, Map, Seat, Start, Return, Continue, Rematch, Mute, Volume, VoiceLevel, Sensitivity, Zoom,
    Effects, Window, Stats, Sync, Captions, CodeClear, MapPrev, MapNext, Quality, Cap, Defaults, Name, SaveName, ClearName
};
// The visible menu and controller must agree. Other districts and the old
// firing range stay available only to unattended regression fixtures.
inline constexpr EAction FrontItems[]={
    EAction::Houses,EAction::Private,EAction::Join,EAction::Sandbox,
    EAction::Orders,EAction::Options,EAction::Quit
};
struct FSelection
{
    EAction Action=EAction::None;
    int Value=0;
};
struct FSettings
{
    FString Tag;
    int Volume=84,Voice=100,Mouse=95,Aim=63,Effects=80,Quality=2,Limit=144;
    bool Muted=false,Stats=false,Sync=false,Guides=true;
    void Read();
    void Apply(ARuinsWalker& Owner,bool Write);
};
struct FShowroom;
class FDispatchTest;
class FGame
{
public:
    explicit FGame(ARuinsWalker& Player);
    ~FGame();
    ARuinsWalker& Owner;
    EPage Page=EPage::Front,Previous=EPage::Front;
    FSelection Click;
    FSettings Preferences;
    FSquadVoice Radio;
    TSharedPtr<FFieldLink> Online;
    TSharedPtr<FFieldScene> Stage;
    TSharedPtr<Volga::Play::Match> Local;
    TSharedPtr<Volga::Play::Observer> Picture;
    TSharedPtr<FDispatchTest> Survey;
    FString Entry,Note,Draft;
    FString DisplayName(int Index) const;
    uint32 SeenRoster=0;
    double Lifetime=0.,Elapsed=0.,Notice=0.,PageTime=0.,LastFrame=0.,ElapsedMatch=0.;
    int Map=0,Slot=1,Choice=0;
    float FOV=82.f;
    bool HoldMode=true;
    int DispatchMap=0;
    bool Guide=false,MapOpen=false,Roster=false,Clean=false,FocusOK=false;
    Volga::Play::Angles Aim{0.,0.};
    Volga::Play::Input Controls;
    void Begin();
    void Stop();
    void Frame(APlayerController& PC,float Dt);
    void Draw(ARuinsOverlay& HUD,UCanvas* Screen,UFont* Title,UFont* Mono,APlayerController* Controller);
    bool OnRange() const {return Page==EPage::Range;}
    void Act(EAction Action,int Value=0);
    void Panel(EPage Next);
    void Message(const FString& Text,double Duration=3.);
    bool Active() const {return Picture && Page!=EPage::Finished;}
    bool Host() const {return !Online || Online->Room.Owns();}
    bool Human(int i) const {return Online?Online->Room.Human(i):i==Slot;}
    void BeginRound(uint32 Seed=0);
    void Front();
    void LeaveRange();
    void Pick(int Index);
    void PickMap(int Index);
    void Preview(double Dt);
    void Simulate(double Dt);
private:
    friend class FDispatchTest;
    friend struct FHouseSite;
    TSharedPtr<FShowroom> Hall;
    double Waited=0.,HoldFire=0.;
    int LastSpawn=-1;
    void VisitRange();
    void Surround();
    void Deploy();
    void Rest();
    void Connect(bool Hosting);
    void Cables(APlayerController& PC);
    void Settings(EAction Which,int Delta);
    void Keys(APlayerController& PC,double Dt);
    void Enlist(APlayerController& PC);
    void Finish();
    void CopyCode();
    void PasteCode();
};
}
