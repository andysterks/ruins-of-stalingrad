#include "Desk/DispatchGame.h"
#include "Desk/DispatchTest.h"
#include "Desk/HouseSite.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;

void FGame::Simulate(double dt)
{
    if(!Picture||!Stage||Page==EPage::Finished)return;
    if(Local && Page!=EPage::Playing)return;
    dt=FMath::Min(dt,.167);
    Events delivered;
    const auto face=[&]()
    {
        const auto& mine=Picture->authority.men[Slot];
        if(LastSpawn!=mine.spawn)
        {
            Aim={mine.yaw,mine.pitch};
            Controls={};
            HoldFire=.198;
            LastSpawn=mine.spawn;
            Owner.bSprintInterrupted=false;
        }
    };
    if(Online)
    {
        if(!Online->Inbox.IsEmpty())Waited=FPlatformTime::Seconds();
        for(const auto& packet:Online->Inbox)
        {
            if(packet.house && Owner.Site->House)
                Owner.Site->House->Receive(*this,*packet.house,packet.round);
            Picture->Intake(packet.round,packet.ack[Slot]);
            delivered.insert(delivered.end(),packet.effects.begin(),packet.effects.end());
        }
        Online->Inbox.Reset();
        if(FPlatformTime::Seconds()-Waited>11.)
        {
            Online->Fault=TEXT("Match data stopped. Rejoin with your room code.");
            return;
        }
    }
    if(!Picture->started)return;
    face();
    Elapsed+=dt;
    ElapsedMatch+=dt;
    if(Page!=EPage::Playing)Controls={};
    while(Elapsed+1.e-8>=TickTime && Picture->authority.phase!=Victory)
    {
        Elapsed-=TickTime;
        Input input=Controls;
        input.yaw=Aim.yaw;
        input.pitch=Aim.pitch;
        Controls.tap=0;
        Controls.air=AirRequest::None;
        Controls.mark={};
        if(Picture->Command(input))
        {
            const auto& me=Picture->display.men[Slot];
            Stage->Immediate(Gun(Slot,me.kit<=Secondary?me.kit:Primary));
        }
        if(Online) Online->Send(input);
        else
        {
            Orders list{};
            list[Slot]=input;
            if(auto* lab=Owner.Site->House.Get())
            {
                lab->Advance(*this);
                if(!lab->Trial.live)
                    for(int i=1;i<Players;++i)list[i].yaw=Local->state.men[i].yaw;
                const auto prior=lab->Trial.orders;
                Local->Advance(list,&lab->Trial);
                if(lab->Trial.orders!=prior)lab->Present(*this);
                else if(lab->Holding)lab->FitCharge(*this);
            }
            else Local->Advance(list);
            Picture->Intake(Local->state,input.serial);
            delivered.insert(delivered.end(),Local->events.begin(),Local->events.end());
            face();
        }
    }
    Picture->Show(dt,Elapsed*TickRate,Aim);
    Stage->MotionScale=Preferences.Effects*.0125;
    Stage->Update(*Picture,delivered,dt,!Owner.Site->House || !Owner.Site->House->External);
    Owner.Eye=Stage->Eye;
    Owner.Look=Stage->Angle;
    FOV=Stage->FieldOfView;
    if(Online && Owner.Site->House)
    {
        auto& lab=*Owner.Site->House;
        lab.UpdateSounds(*this,dt);
        lab.PlacementView(*this);
        lab.PlaceView(*this);
    }
    if(Picture->authority.phase==Victory && (!Owner.Site->House || Online))Finish();
}
void FGame::Frame(APlayerController& pc,float dt)
{
    Lifetime+=dt;
    PageTime+=dt;
    Notice=Approach(Notice,0.,dt);
    HoldFire=Approach(HoldFire,0.,dt);
    if(auto* View=pc.GetWorld()->GetGameViewport())FocusOK=View->Viewport&&View->Viewport->HasFocus();
    if(auto* lab=Owner.Site->House.Get();lab && !Online)
    {
        if(Survey)Survey->Advance();
        if((lab->Paused || (Local && Local->state.phase==Victory)) &&
            (pc.WasInputKeyJustPressed(EKeys::F1) || Click.Action==EAction::Return))
        {
            Front();
            LastFrame=FPlatformTime::Seconds();
            return;
        }
        if(lab->Cinematic())lab->Film(*this,dt,Owner.Eye,Owner.Look);
        else lab->Play(*this,pc,dt);
        LastFrame=FPlatformTime::Seconds();
        return;
    }
    const auto pending=Click;
    Click={};
    if(Survey)Survey->Advance();
    else if(pending.Action!=EAction::None)Act(pending.Action,pending.Value);
    else if(Online && Owner.Site->House && Page==EPage::Playing && Picture && Picture->started)
        Owner.Site->House->ReadControls(*this,pc,dt);
    else Keys(pc,dt);
    if(OnRange() || (Owner.Site->House && !Online))return;
    Cables(pc);
    if(Stage)Simulate(dt);
    else Preview(dt);
    LastFrame=FPlatformTime::Seconds();
}
}
