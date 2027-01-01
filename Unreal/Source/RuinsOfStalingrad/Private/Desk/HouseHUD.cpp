#include "Desk/Print.h"
#include "Desk/HouseSite.h"

namespace Dispatch
{
using namespace Paper;
using namespace Volga::Play;

// Share these meters across the live HUD, command map and squad reports.
void FPrint::SupportRow(float left,float y,float width,bool battery,float alpha)
{
    const auto& trial=G.Owner.Site->House->Trial;
    const int team=Team(G.Slot);
    const int limit=battery?HouseTrial::BarrageLimit:HouseTrial::AirLimit;
    const int count=battery?trial.BarrageLeft(team):trial.AirLeft(team);
    const int time=battery?trial.BarrageSeconds(team):trial.WaitSeconds(team);
    const auto shade=!count?Soft:time?Brass:Ally;
    const FString status=time?FString::Printf(TEXT("REARM %d:%02d"),time/60,time%60):
        FString(!count?TEXT("SPENT"):TEXT("READY"));
    const float pitch=width>=350?18.f:14.f;
    Type(battery?TEXT("BARRAGES"):TEXT("AIR"),left,y,17,count?Ivory:Fade,Mono,0,80,alpha);
    for(int k=0;k<limit;++k)
        Rect(left+89+pitch*k,y+5,pitch-3,7,k<count?shade:Bar,alpha);
    Type(FString::Printf(TEXT("%d/%d"),count,limit),left+98+pitch*HouseTrial::AirLimit,y,17,count?Ivory:Fade,Mono,0,34,alpha);
    Type(status,left+width,y,17,shade,Mono,1,width-142-pitch*HouseTrial::AirLimit,alpha);
}

void FPrint::SupportReport(float right,float y)
{
    SupportRow(right-674,y,327,false);
    Rect(right-337,y,1,18,Border);
    SupportRow(right-327,y,327,true);
}

void FPrint::House()
{
    const auto& lab=*G.Owner.Site->House;
    const auto& trial=lab.Trial;
    const auto& state=G.Picture->display;
    const auto& p=state.men[G.Slot];
    const auto& h=trial.house;
    const bool end=state.phase==Victory;
    const auto side=trial.live?h.goal:lab.ViewHouse;
    const bool west=side==Volga::Breakage::West17;
    const FString house=west?TEXT("HOUSE 17"):TEXT("HOUSE 16");
    const bool muster=state.phase==Muster;
    const bool seated=p.Alive() && !lab.External && !muster;
    const bool leader=Class(G.Slot)==Leader;
    const float left=X+44,right=W-X-44;
    const int squad=Team(G.Slot);
    const auto name=[&](int team){return team==0?TEXT("GERMAN"):team==1?TEXT("SOVIET"):TEXT("NEUTRAL");};
    if(!G.Online && (lab.Paused || end || G.Roster))
    {
        const float x=CX-592,y=CY-354,width=1184;
        const bool menu=end||lab.Paused;
        const auto accent=end?(state.winner==Team(G.Slot)?Ally:Foe):Brass;
        Rect(0,0,W,H,Ink,menu?.67f:.44f);
        Rect(x,y,width,708,Base,.969f);
        Rect(x,y,width,4,accent);
        Type(FString(TEXT("TWIN HOUSES     /     "))+house+(trial.live?TEXT("     /     3 v 3"):TEXT("     /     SANDBOX")),
            x+43,y+31,17,Brass,Label);
        const auto heading=end?FString::Printf(TEXT("%s VICTORY"),name(state.winner)):
            lab.Paused?FString(TEXT("Paused")):FString(TEXT("Squad report"));
        Type(heading,x+42,y+65,49,Ivory,Bold);
        if(trial.live)
        {
            const int sec=FMath::Max(0,FMath::CeilToInt32(state.clock));
            Type(state.phase==Overtime?FString(TEXT("OVERTIME")):FString::Printf(TEXT("%d:%02d"),sec/60,sec%60),
                x+width-43,y+40,39,Ivory,Mono,1);
            const FString owner=h.owner<0?TEXT("NEUTRAL"):FString::Printf(TEXT("%s CONTROL"),name(h.owner));
            Type(owner,x+width-43,y+95,18,h.owner<0?Fade:h.owner==Team(G.Slot)?Ally:Foe,Label,1);
        }
        else Type(TEXT("DAMAGE TEST"),x+width-43,y+81,20,Fade,Label,1);
        Squads(x,y+144,width,false);
        Type(TEXT("K/D   KILLS PER DEATH     /     --   NO DEATHS"),x+43,y+568,16,Fade,Mono);
        if(trial.live && !end)SupportReport(x+width-43,y+567);
        Rect(x+42,y+606,width-84,1,Border);
        Type(end?TEXT("ENTER   Next round"):lab.Paused?TEXT("ESC   Resume"):TEXT("Release TAB to return"),
            x+43,y+638,21,Brass,Bold);
        if(menu)
        {
            const bool back=Press(x+273,y+622,188,50,EAction::Return);
            Type(TEXT("F1   Main menu"),x+285,y+638,21,back?Brass:Ivory,Bold);
            Type(trial.live?TEXT("F5   New round      F7   Sandbox      Q   Quit"):
                TEXT("F5   Reset      F6   Shuffle      F7   Fight bots      Q   Quit"),
                x+width-43,y+639,19,Ivory,Mono,1,644);
        }
        else Type(TEXT("ROUND IN PROGRESS"),x+width-43,y+638,18,Silver,Label,1);
        return;
    }

    if(seated)
    {
        Tracker();
        Reticle();
        Combat();
    }
    else if(!p.Alive() && !lab.External)Casualty();

    const float alpha=p.aim>.4?.59f:1.f;
    auto ribbon=[&](float x,float y,float span,const FString& message,uint32 ink)
    {
        Rect(x,y,span,41,Ink,.81f*alpha);
        Type(message,x+.5f*span,y+11,19,ink,Mono,.5f,span-24,alpha);
    };
    Rect(left,36,293,80,Ink,.845f*alpha);
    Rect(left,36,4,80,Brass,alpha);
    Type(house,left+19,47,29,Ivory,Caps,0,176,alpha);
    Type(trial.live?TEXT("3 v 3"):TEXT("TEST"),left+274,52,18,Brass,Mono,1,72,alpha);
    const auto room=west?TEXT("West  /  Red brick"):TEXT("East  /  Ochre plaster");
    const auto goal=h.owner==squad?TEXT("Defend until the final bell"):TEXT("Capture and hold until the bell");
    Type(trial.live?goal:lab.External?TEXT("Street camera"):room,left+19,85,18,Fade,Regular,0,259,alpha);

    if(trial.live)
    {
        const int seconds=FMath::CeilToInt32(state.clock);
        const uint32 shade=h.owner<0?Ivory:h.owner==squad?Ally:Foe;
        const bool contested=h.bodies[0] && h.bodies[0]==h.bodies[1];
        const auto desc=muster?TEXT("DEPLOY IN"):contested?TEXT("CONTESTED"):h.taking==squad?TEXT("CAPTURING"):
            h.taking==1-squad?TEXT("ENEMY TAKING"):name(h.owner);
        Rect(CX-176,36,352,70,Ink,.839f);
        Type(desc,CX-154,51,23,h.taking>=0&&!contested?(h.taking==squad?Ally:Foe):shade,Caps);
        Type(state.phase==Overtime?FString(TEXT("OVERTIME")):FString::Printf(TEXT("%d:%02d"),seconds/60,seconds%60),
            CX+155,47,28,Ivory,Mono,1,120);
        Rect(CX-154,86,308,5,Bar);
        Rect(CX-154,86,308.f*(float(h.ticks)/Occupation::Hold),5,h.taking==1-squad?Foe:Ally);
        if(seated && !Volga::Breakage::Inside(h.goal,p.pos) && p.aim<.38)
            Destination(Volga::Breakage::Orient(h.goal,{0.,-17.94,5.64}),house,shade,1,true,.92f);
        if(muster)
        {
            ribbon(CX-264,CY+128,528,TEXT("Outnumber them inside for 8 s to capture"),Brass);
            ribbon(CX-264,CY+171,528,TEXT("Hold the house when the clock runs out"),Ivory);
        }
        if((muster || state.tick<7*TickRate) && p.aim<.38)
            ribbon(CX-184,116,368,west?TEXT("WEST   /   RED BRICK"):TEXT("EAST   /   OCHRE PLASTER"),Silver);
    }
    const bool locked=!trial.AirReady(squad);
    const bool spent=!HouseTrial::Carries(G.Slot) || (trial.live && trial.chargeUsed[G.Slot]);
    if(trial.live && !end)
    {
        const float x=right-397;
        Rect(x,36,397,68,Ink,.86f*alpha);
        SupportRow(x+17,46,363,false,alpha);
        SupportRow(x+17,76,363,true,alpha);
    }
    const float line=trial.live?106.f:36.f;
    if(lab.Holding)
    {
        const float fraction=float(trial.planting[G.Slot].ticks)/Planting::Duration;
        const float seconds=float((Planting::Duration-trial.planting[G.Slot].ticks)*TickTime);
        Rect(CX-182,CY+141,364,66,Ink,.91f);
        Type(FString::Printf(TEXT("HOLD 6    PLANTING    %.1f s"),seconds),CX,CY+152,20,Ivory,Mono,.5f,326);
        Rect(CX-162,CY+186,324,5,Bar);
        Rect(CX-162,CY+186,324*fraction,5,Brass);
    }
    float nextLine=line;
    const auto alert=[&](const FString& message,uint32 ink){
        ribbon(right-397,nextLine,397,message,ink);
        nextLine+=43;
    };
    for(int i=0;i<trial.Active();++i)
    {
        const auto& shot=trial.StrikeAt(i);
        const bool barrage=Volga::Breakage::IsBarrage(shot.target.source);
        const bool heavy=shot.target.source==Volga::Breakage::Source::Artillery;
        const auto* guns=heavy?TEXT("ARTILLERY"):TEXT("MORTARS");
        const double spread=Volga::Breakage::ScatterRadius(shot.target.source);
        const bool charge=shot.target.source==Volga::Breakage::Source::Charge;
        const bool dive=shot.target.source==Volga::Breakage::Source::Dive;
        const bool ours=Team(shot.author)==Team(G.Slot);
        const bool near=(p.Eye()-shot.target.point).Sq()<64.;
        const bool building=Volga::Breakage::OnBuilding(shot.target.side,shot.target.order);
        const double remains=FMath::Max(0.,-shot.Seconds());
        const FString address=building?FString::Printf(TEXT("HOUSE %d"),Volga::Breakage::Number(shot.target.side)):
            shot.failure.carriage.added?FString(TEXT("TRAM 17")):FString(TEXT("STREET"));
        const FString source=charge?shot.author==G.Slot?FString(TEXT("FUSE")):
            G.DisplayName(shot.author).ToUpper()+TEXT("   /   FUSE"):dive?FString(squad?TEXT("DIVE"):TEXT("STUKA")):FString(TEXT("BOMBER"));
        if(barrage)
        {
            const bool threatened=(p.pos-shot.target.order).FlatSq()<Volga::Square(spread+6.);
            if(ours && remains>0.)
                alert(FString::Printf(TEXT("%s    /    %.1f s"),guns,remains),Brass);
            else if((ours || (threatened && remains<=(heavy?2.9:1.75))) && shot.Seconds()<shot.target.LastImpact()*TickTime+.6)
            {
                // Count strikes at their actual impact ticks. Keep the
                // warning for nearby players even on a friendly barrage.
                if(ours)
                {
                    const int count=shot.target.Count();
                    const int fired=FMath::Clamp(1+shot.elapsed/shot.target.Gap(),1,count);
                    alert(FString::Printf(TEXT("%s  %d/%d   %s"),guns,fired,count,
                        threatened?TEXT("TAKE COVER"):TEXT("FIRING")),threatened?Foe:Brass);
                }
                else alert(FString::Printf(TEXT("%s   /   TAKE COVER"),guns),Foe);
            }
        }
        else if(!ours)
        {
            if(charge && near && remains>0.)
                alert(FString::Printf(TEXT("SATCHEL NEARBY    /    %.1f s"),remains),Foe);
            else if(!charge && remains<=3. && shot.Seconds()<.55)
                alert(TEXT("ENEMY AIRCRAFT    /    TAKE COVER"),Foe);
        }
        else
        {
            alert(remains>0.?FString::Printf(TEXT("%s   /   %s    %.1f s"),*source,*address,remains):
                FString::Printf(TEXT("%s   /   %s"),*address,shot.failure.Broke()?TEXT("DEBRIS FALLING"):TEXT("IMPACT")),
                remains<2.?Foe:Brass);
            if(!trial.live)
                alert(FString::Printf(TEXT("%d WOUNDED    %d KILLED"),shot.injuries,shot.buried),Silver);
        }
    }
    if(!lab.Holding && !trial.busy && (seated || !trial.live) && p.aim<.38)
    {
        float y=line;
        if(leader && !locked)
        {
            ribbon(right-397,y,397,squad?TEXT("5  Quick dive    7 / M  Map"):TEXT("5  Quick Stuka    7 / M  Map"),Ivory);
            y+=43;
        }
        if(leader && trial.BarrageReady(squad))
        {
            ribbon(right-397,y,397,TEXT("8  Mortars     9  Artillery"),Ivory);
            y+=43;
        }
        if(!spent && !lab.External)ribbon(right-397,y,397,TEXT("Hold 6   Satchel   /   5 s"),Fade);
    }
    for(int worker=squad;worker<Players;worker+=2)
    {
        if(worker==G.Slot || !trial.planting[worker].ticks)continue;
        alert(FString::Printf(TEXT("%s   /   PLANTING   %.1f s"),*G.DisplayName(worker).ToUpper(),
            (Planting::Duration-trial.planting[worker].ticks)*TickTime),Ally);
    }
    if(seated && !lab.Holding)for(int i=0;i<trial.Active();++i)
    {
        const auto& shot=trial.StrikeAt(i);
        if(Team(shot.author)!=squad)continue;
        const auto kind=shot.target.source;
        const bool barrage=Volga::Breakage::IsBarrage(kind);
        const bool heavy=kind==Volga::Breakage::Source::Artillery;
        if(barrage?shot.elapsed>=shot.target.LastImpact():shot.elapsed>=0 || kind!=Volga::Breakage::Source::Pass)continue;
        const auto center=shot.target.order;
        const double radius=barrage?Volga::Breakage::ScatterRadius(kind):Volga::Breakage::MarkRadius;
        FVector2D prev{},now{};
        bool front=false;
        for(int k=0;k<=72;++k)
        {
            const bool shown=Project(center+Volga::Direction(k*Volga::Pi/36.)*radius,now);
            if(front && shown && k%4 && FMath::Abs(now.X-CX)<W*2. && FMath::Abs(now.Y-CY)<H*2.)
            {
                Stroke(prev.X,prev.Y,now.X,now.Y,Ink,4.6f,.74f);
                Stroke(prev.X,prev.Y,now.X,now.Y,Brass,2.7f,.95f);
            }
            front=shown;prev=now;
        }
        if(Project(center,now))
        {
            Diamond(now.X,now.Y,7.f,Brass,2.2f);
            Type(heavy?TEXT("ARTILLERY   /   16 m"):barrage?TEXT("MORTARS    /    12 m"):TEXT("FOUR BOMBS    /    4.5 m"),now.X,now.Y-43,18,Ivory,Mono,.5f,285,1,true);
        }
    }
    if(lab.Hint>0.)ribbon(CX-332,CY+126,664,lab.Status,Brass);
    if(!trial.live && !lab.Holding && p.aim<.3)
    {
        const float bottom=lab.External?H-89:123;
        const float start=lab.External?CX-406:left;
        ribbon(start,bottom,812,TEXT("H  Other house    V  View    F5  Reset    F6  Shuffle    F7  Fight bots    F8  HUD"),Silver);
    }
    if(trial.live && !lab.Holding && p.aim<.3 && state.tick<12*TickRate)
        ribbon(left,122,293,G.Online?TEXT("M  Map   TAB  K/D   V  Talk"):TEXT("M  Map   TAB  K/D"),Silver);
    if(!G.Online && G.Preferences.Stats)Stats();
}
}
