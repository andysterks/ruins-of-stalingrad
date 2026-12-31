#include "Desk/DispatchGame.h"
#include "Desk/DispatchTest.h"
#include "Desk/HouseSite.h"
#include "Misc/CommandLine.h"

#include "Combat/Range.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ProceduralMeshComponent.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
FGame::FGame(ARuinsWalker& Walker):Owner(Walker){}
FGame::~FGame(){Stop();}
void FGame::Begin()
{
    Preferences.Read();
    Preferences.Apply(Owner,false);
    Radio.Muted=Preferences.Muted;
    Radio.Volume=float(Preferences.Voice)*.01f;
    Owner.GetCharacterMovement()->DisableMovement();
    Owner.SetActorEnableCollision(false);
    if(Owner.Rifle)Owner.Rifle->SetHiddenInGame(true);
    Map=Tenements;
    Owner.Site->ShowFigures(false);
    if(Owner.Site->House)
    {
        Slot=0;
        auto& trial=*Owner.Site->House;
        if(trial.Cinematic())
        {
            Panel(EPage::Playing);
            Clean=true;
        }
        else
        {
            uint32 seed=FPlatformTime::Cycles();
            FParse::Value(FCommandLine::Get(),TEXT("HouseSeed="),seed);
            trial.Reset(*this,seed,FParse::Param(FCommandLine::Get(),TEXT("HouseCombat")));
        }
        return;
    }
    Panel(EPage::Front);
    Preview(0.);
    FDispatchTest::Start(*this);
}
void FGame::Stop()
{
    Radio.End();
    if(Online)Online->Drop();
    Online.Reset();Local.Reset();Stage.Reset();Picture.Reset();Hall.Reset();
}
void FGame::Rest()
{
    Stage.Reset();Local.Reset();Picture.Reset();
    Owner.Range.Reset();
    Owner.bThirdPerson=false;
    Owner.bClean=Owner.bMap=false;
    Controls={};
    Aim={0.,0.};
    HoldFire=0.;
    Guide=Roster=MapOpen=Clean=false;
    LastSpawn=-1;
}
void FGame::Panel(EPage next)
{
    if(Owner.bThirdPerson) Owner.SetThirdPerson(false);
    if(next!=EPage::Range)
    {
        Owner.bMap=false;
        Owner.SetMenu(next!=EPage::Playing);
    }
    Guide=Roster=MapOpen=false;
    HoldFire=next==EPage::Playing?.162:0.;
    Page=next;PageTime=0.;Choice=0;
    Click={};Controls={};
}
void FGame::Front()
{
    const bool renew=Stage.IsValid() || Owner.Range.IsValid();
    Radio.End();
    if(Online)Online->Drop();
    Online.Reset();
    HoldMode=true;
    Map=Tenements;
    if(Owner.bThirdPerson) Owner.SetThirdPerson(false);
    Rest();
    Owner.GetCharacterMovement()->DisableMovement();
    Owner.SetActorEnableCollision(false);
    if(Owner.Rifle) Owner.Rifle->SetHiddenInGame(true);
    Owner.ChangeSite(Map,false,renew);
    Owner.Site->ShowFigures(false);
    Panel(EPage::Front);
    Preview(0.);
}
void FGame::VisitRange()
{
    Rest();
    Hall.Reset();
    Owner.ChangeSite(WorksBlock,false,true);
    Owner.SetActorEnableCollision(true);
    Owner.Range=MakeShared<Arsenal::FRange>();
    Owner.Range->Init(Owner,FPlatformTime::Cycles());
    Owner.bFigures=Owner.bDisplayRifle=true;
    Owner.Intro=6.;
    Owner.Zoom=0.;
    Owner.Place(0);
    Panel(EPage::Range);
}
void FGame::LeaveRange(){Front();}
void FGame::Message(const FString& text,double duration)
{
    Note=text;Notice=duration;
}
void FGame::PickMap(int index)
{
    if(HoldMode || index<0 || index>=DistrictCount || Map==index)return;
    if(Online&&Online->Ready()&&Page==EPage::Room)
    {
        if(Host())Online->Send(Wire::DistrictVote,index);
        return;
    }
    Map=index;
    Surround();
}
void FGame::Pick(int index)
{
    if(index<0||index>=Players||Slot==index)return;
    if(Online&&Online->Ready())
    {
        if(Online->Room.Human(index))
        {
            Message(TEXT("Seat occupied. Pick a kit marked BOT."));
            return;
        }
        Online->Send(Wire::Seat,index);
        return;
    }
    Slot=index;
}
void FGame::Connect(bool hosting)
{
    if(!hosting && Entry.Len()!=Wire::Invite)
    {
        Message(TEXT("Enter the six characters from your host."));return;
    }
    Online=MakeShared<FFieldLink>();
    Previous=Page;
    Panel(EPage::Wait);
    Notice=0.;
    Online->Call(Map,Slot,hosting?FString():Entry,Preferences.Tag,hosting && HoldMode);
}
FString FGame::DisplayName(int index) const
{
    if(index<0||index>=Players)return {};
    if(Online&&Online->Ready())
    {
        const auto& tag=Online->Room.Names[index];
        if(!tag.IsEmpty())return tag;
    }
    if(Page==EPage::Host&&index==Slot&&!Preferences.Tag.IsEmpty())return Preferences.Tag;
    return UTF8_TO_TCHAR(Names[index]);
}
void FGame::CopyCode()
{
    if(!Online||!Online->Ready())return;
    FPlatformApplicationMisc::ClipboardCopy(*Online->Room.Code);
    Message(TEXT("Room code copied"),1.72);
}
void FGame::PasteCode()
{
    FString Text;
    FPlatformApplicationMisc::ClipboardPaste(Text);
    FString Candidate;
    for(TCHAR C:Text.ToUpper())
    {
        if(FChar::IsWhitespace(C)||C=='-')continue;
        if(!((C>='A'&&C<='Z'&&C!='I'&&C!='O')||(C>='2'&&C<='9')) || Candidate.Len()>=6)
        {
            Candidate.Reset();break;
        }
        Candidate.AppendChar(C);
    }
    if(Candidate.Len()==6){Entry=Candidate;Notice=0.;}
    else Message(TEXT("Copy just the six-character room code."));
}
void FGame::BeginRound(uint32 seed)
{
    if(!Owner.Site || Map<0||Map>=DistrictCount||Slot<0||Slot>=Players)return;
    Rest();
    Notice=0.;
    Owner.GetCharacterMovement()->DisableMovement();
    Owner.SetActorEnableCollision(false);
    Deploy();
    Picture=MakeShared<Observer>(*Owner.Site->Land,Slot,Online.IsValid());
    Stage=MakeShared<FFieldScene>();
    Stage->Init(Owner,Slot);
    if(Online && Owner.Site->House)Owner.Site->House->LoadSounds(*this);
    SeenRoster=0;
    Elapsed=ElapsedMatch=0.;
    if(!Online)
    {
        Local=MakeShared<Match>(*Owner.Site->Land);
        Local->Begin(seed?seed:FPlatformTime::Cycles(),1<<Slot);
        Picture->Intake(Local->state,0);
    }
    Panel(EPage::Playing);
    Waited=FPlatformTime::Seconds();
}
void FGame::Finish()
{
    Panel(EPage::Finished);
    Notice=0.;
    Clean=false;
}
void FGame::Cables(APlayerController& PC)
{
    if(!Online)return;
    Online->Maintain();
    if(!Online->Fault.IsEmpty())
    {
        const FString Error=Online->Fault;
        const bool inRoom=Online->Room.Member();
        const bool join=Previous==EPage::Join;
        if(inRoom)Entry=Online->Room.Code;
        Front();
        if(join||inRoom)Panel(EPage::Join);
        Message(Error,6.);
        return;
    }
    if(!Online->Tip.IsEmpty())
    {
        Message(Online->Tip);
        Online->Tip.Reset();
    }
    if(!Online->Ready())return;
    const auto& room=Online->Room;
    if(!room.Houses && !Survey)
    {
        Front();
        Message(TEXT("Choose a Twin Houses room with the current build."),6.);
        return;
    }
    HoldMode=room.Houses;
    if(room.Status==0)
    {
        if(Page==EPage::Wait||Page==EPage::Finished||Stage)
        {
            Rest();Panel(EPage::Room);
        }
        Slot=room.Own;
        Map=room.Map;
        Surround();
    }
    else if(!Stage)
    {
        Slot=room.Own;
        Map=room.Map;
        BeginRound();
    }
    if(Stage && SeenRoster!=Online->RosterId)
    {
        SeenRoster=Online->RosterId;
        for(int i=0;i<Players;++i)Stage->News.Tags[i]=room.Names[i];
    }
    const bool speaking=FocusOK && !FApp::IsUnattended() && PC.IsInputKeyDown(EKeys::V) &&
        !PC.IsInputKeyDown(EKeys::LeftControl) && !PC.IsInputKeyDown(EKeys::RightControl);
    Radio.Tick(&Owner,*Online,speaking);
}
void FGame::Act(EAction action,int value)
{
    using A=EAction;
    const auto page=Page;
    if(action==A::None)return;
    if(action==A::Confirm)
    {
        if(page==EPage::Front)
        {
            Act(FrontItems[Choice]);return;
        }
        if(page==EPage::Tag)action=A::SaveName;
        if(page==EPage::Break)action=A::Continue;
        if(page==EPage::Exit)action=A::Yes;
        if(page==EPage::Finished)action=A::Rematch;
        if(page==EPage::Orders||page==EPage::Options)action=A::Back;
        if(page==EPage::Join||page==EPage::Solo||page==EPage::Host||page==EPage::Room)action=A::Start;
    }
    switch(action)
    {
    case A::Name:
        if(page!=EPage::Host&&page!=EPage::Join&&page!=EPage::Front)return;
        Previous=page;Draft=Preferences.Tag;Notice=0.;Panel(EPage::Tag);break;
    case A::SaveName:
        if(page!=EPage::Tag)return;
        Preferences.Tag=Draft;
        Preferences.Apply(Owner,true);
        Panel(Previous);break;
    case A::ClearName:Draft.Reset();break;
    case A::Solo:
        if(!Survey)break;
        HoldMode=false;
        Map=WorksBlock;
        Panel(EPage::Solo);break;
    case A::Private:
        DispatchMap=WorksBlock;
        HoldMode=true;
        Map=Tenements;
        Surround();
        Panel(EPage::Host);
        break;
    case A::Mode:
        if(!Survey || page!=EPage::Host || Online)break;
        if(!HoldMode)DispatchMap=Map;
        HoldMode=value!=0;
        Map=HoldMode?Tenements:DispatchMap;
        Surround();
        break;
    case A::Join:Panel(EPage::Join);Notice=0.;break;
    case A::Start:
        if(page==EPage::Join || page==EPage::Host)Connect(page==EPage::Host);
        else if(page==EPage::Solo)BeginRound();
        else if(page==EPage::Room && Online && Host())Online->Send(Wire::Launch);
        break;
    case A::Rematch:
        if(page!=EPage::Finished)return;
        if(Online)
        {
            if(Host())Online->Send(Wire::Reform);
        }
        else
        {
            Front();Act(A::Solo);
        }
        break;
    case A::Copy:CopyCode();break;
    case A::CodeClear:Entry.Reset();Notice=0.;break;
    case A::Paste:PasteCode();break;
    case A::Back:
        if(page==EPage::Front){Previous=page;Panel(EPage::Exit);}
        else if(page==EPage::Playing)
        {
            if(MapOpen||Guide){MapOpen=Guide=false;break;}
            Panel(EPage::Break);
        }
        else if(page==EPage::Break)Panel(EPage::Playing);
        else if(page==EPage::Options||page==EPage::Orders||page==EPage::Tag||page==EPage::Exit)Panel(Previous);
        else Front();
        Notice=0.;
        break;
    case A::Return:Front();break;
    case A::Continue:Panel(EPage::Playing);break;
    case A::Seat:Pick(value);break;
    case A::Map:PickMap(value);break;
    case A::MapPrev:PickMap((Map+DistrictCount-1)%DistrictCount);break;
    case A::MapNext:PickMap((Map+1)%DistrictCount);break;
    case A::Range:if(Survey)VisitRange();break;
    case A::Houses:
    case A::Sandbox:
        if(page!=EPage::Front || Online)break;
        Rest();
        Hall.Reset();
        HoldMode=true;
        Map=Tenements;
        Slot=0;
        Owner.ChangeSite(Map,true,true,true);
        Owner.Site->House->Reset(*this,FPlatformTime::Cycles(),action==A::Houses);
        break;
    case A::Orders:Previous=page;Panel(EPage::Orders);break;
    case A::Options:Previous=page;Panel(EPage::Options);break;
    case A::Quit:Previous=page;Panel(EPage::Exit);break;
    case A::Yes:
        Stop();
        UKismetSystemLibrary::QuitGame(&Owner,Cast<APlayerController>(Owner.GetController()),EQuitPreference::Quit,false);
        break;
    default:Settings(action,value);break;
    }
}
}
