#include "Desk/Print.h"
#include "Desk/HouseSite.h"

namespace Dispatch
{
using namespace Paper;
using namespace Volga::Play;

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
    const bool seated=p.Alive() && !lab.External;
    const float left=X+44,right=W-X-44;
    const auto name=[&](int team){return team==0?TEXT("GERMAN"):team==1?TEXT("SOVIET"):TEXT("NEUTRAL");};
    if(lab.Paused || end)
    {
        Rect(0,0,W,H,Ink,.65f);
        Rect(CX-361,CY-166,722,322,Base,.97f);
        Rect(CX-361,CY-166,6,322,Brass);
        Type(FString(TEXT("TWIN HOUSES    /    "))+house,CX,CY-114,20,Brass,Mono,.5f);
        Type(end?FString::Printf(TEXT("%s VICTORY"),name(state.winner)):FString(TEXT("Paused")),CX,CY-66,52,Ivory,Bold,.5f);
        Type(end?TEXT("ENTER    Next round           Q    Quit to desktop"):TEXT("ESC    Resume           Q    Quit to desktop"),CX,CY+20,22,Ivory,Regular,.5f);
        Type(trial.live?TEXT("F5   New round            F7   Sandbox"):TEXT("F5   Reset     F6   Shuffle     F7   Fight bots"),CX,CY+84,19,Fade,Mono,.5f);
        return;
    }

    if(seated)
    {
        Tracker();
        Reticle();
        Combat();
    }
    else if(!p.Alive() && !lab.External)
    {
        const int sec=FMath::Max(1,FMath::CeilToInt32(p.knocked));
        Type(TEXT("KILLED IN ACTION"),CX,H-131,27,Ivory,Caps,.5f,0,.94f,true);
        Type(FString::Printf(TEXT("Returning in %d s"),sec),CX,H-93,22,Brass,Regular,.5f,0,1.f,true);
    }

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
    const auto goal=h.owner==0?TEXT("Defend until the final bell"):TEXT("Capture and hold until the bell");
    Type(trial.live?goal:lab.External?TEXT("Street camera"):room,left+19,85,18,Fade,Regular,0,259,alpha);

    if(trial.live)
    {
        const int seconds=FMath::CeilToInt32(state.clock);
        const uint32 shade=h.owner==0?Ally:h.owner==1?Foe:Ivory;
        const bool contested=h.bodies[0] && h.bodies[0]==h.bodies[1];
        const auto desc=contested?TEXT("CONTESTED"):h.taking==0?TEXT("CAPTURING"):
            h.taking==1?TEXT("ENEMY TAKING"):name(h.owner);
        Rect(CX-176,36,352,70,Ink,.839f);
        Type(desc,CX-154,51,23,h.taking>=0&&!contested?(h.taking?Foe:Ally):shade,Caps);
        Type(state.phase==Overtime?FString(TEXT("OVERTIME")):FString::Printf(TEXT("%d:%02d"),seconds/60,seconds%60),
            CX+155,47,28,Ivory,Mono,1,120);
        Rect(CX-154,86,308,5,Bar);
        Rect(CX-154,86,308.f*(float(h.ticks)/Occupation::Hold),5,h.taking==1?Foe:Ally);
        if(seated && !Volga::Breakage::Inside(h.goal,p.pos) && p.aim<.38)
            Destination(Volga::Breakage::Orient(h.goal,{0.,-17.94,5.64}),house,shade,1,true,.92f);
        if(state.tick<4*TickRate && p.aim<.38)
            ribbon(CX-184,116,368,west?TEXT("WEST   /   RED BRICK"):TEXT("EAST   /   OCHRE PLASTER"),Silver);
    }
    const bool locked=trial.live&&trial.sortieUsed;
    const bool spent=trial.live&&trial.chargeUsed;
    if(lab.Holding)
    {
        const float fraction=float(trial.planting.ticks)/Planting::Duration;
        const float seconds=float((Planting::Duration-trial.planting.ticks)*TickTime);
        Rect(CX-182,CY+141,364,66,Ink,.91f);
        Type(FString::Printf(TEXT("HOLD 6    PLANTING    %.1f s"),seconds),CX,CY+152,20,Ivory,Mono,.5f,326);
        Rect(CX-162,CY+186,324,5,Bar);
        Rect(CX-162,CY+186,324*fraction,5,Brass);
    }
    else if(trial.busy)
    {
        const auto title=trial.target.source==Volga::Breakage::Source::Charge?TEXT("FUSE"):
            trial.target.source==Volga::Breakage::Source::Dive?TEXT("STUKA"):TEXT("LIGHT BOMBER");
        const double remains=FMath::Max(0.,-lab.Clock);
        const int address=Volga::Breakage::Number(trial.target.side);
        ribbon(right-339,36,339,remains>0.?FString::Printf(TEXT("%s   /   HOUSE %d    %.1f s"),title,address,remains):
            FString::Printf(TEXT("HOUSE %d   /   %s"),address,trial.failure.changed?TEXT("DEBRIS FALLING"):TEXT("IMPACT")),remains<2.?Foe:Brass);
        if(!trial.live)
            ribbon(right-339,79,339,FString::Printf(TEXT("%d WOUNDED    %d KILLED"),trial.injuries,trial.buried),Silver);
    }
    else if(lab.Area)
        ribbon(right-381,36,381,TEXT("LMB   Confirm     RMB   Cancel"),Brass);
    else if(!lab.External || !trial.live)
    {
        if(!locked)ribbon(right-337,36,337,TEXT("5   Stuka      7   Light bomber"),Ivory);
        if(!spent && !lab.External)ribbon(right-337,locked?36:79,337,TEXT("Hold 6   Satchel   /   5 s"),Fade);
    }
    if(seated && !lab.Holding && (lab.Area || (trial.busy && lab.Clock<0. &&
        trial.target.source==Volga::Breakage::Source::Pass)))
    {
        if(lab.Valid || !lab.Area)
        {
            const auto center=lab.Area?lab.Selected.order:trial.target.order;
            constexpr double radius=Volga::Breakage::MarkRadius;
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
                Type(TEXT("FOUR BOMBS    /    4.5 m"),now.X,now.Y-43,18,Ivory,Mono,.5f,285,1,true);
            }
        }
        else ribbon(CX-195,CY+55,390,TEXT("Aim at either street facade"),Brass);
    }
    if(lab.Hint>0.)ribbon(CX-332,CY+126,664,lab.Status,Brass);
    if(!trial.live && !lab.Area && !lab.Holding && p.aim<.3)
    {
        const float bottom=lab.External?H-89:123;
        const float start=lab.External?CX-406:left;
        ribbon(start,bottom,812,TEXT("H  Other house    V  View    F5  Reset    F6  Shuffle    F7  Fight bots    F8  HUD"),Silver);
    }
    if(G.Preferences.Stats)Stats();
}
}
