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
    const bool seated=p.Alive() && !lab.External;
    const float left=X+44,right=W-X-44;
    const auto name=[&](int team){return team==0?TEXT("GERMAN"):team==1?TEXT("SOVIET"):TEXT("NEUTRAL");};
    if(lab.Paused || end)
    {
        Rect(0,0,W,H,Ink,.65f);
        Rect(CX-361,CY-166,722,322,Base,.97f);
        Rect(CX-361,CY-166,6,322,Brass);
        Type(TEXT("TWIN HOUSES    /    HOUSE 17"),CX,CY-114,20,Brass,Mono,.5f);
        Type(end?FString::Printf(TEXT("%s VICTORY"),name(state.winner)):FString(TEXT("Paused")),CX,CY-66,52,Ivory,Bold,.5f);
        Type(end?TEXT("Your squad must own the house when time runs out."):TEXT("ESC    Resume           Q    Quit to desktop"),CX,CY+20,22,Ivory,Regular,.5f);
        Type(TEXT("F5   Replay     F6   New seed     F7   Switch mode"),CX,CY+84,19,Fade,Mono,.5f);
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
    Type(TEXT("HOUSE 17"),left+19,47,29,Ivory,Caps,0,176,alpha);
    Type(trial.live?TEXT("3 v 3"):TEXT("TEST"),left+274,52,18,Brass,Mono,1,72,alpha);
    Type(trial.live?TEXT("Hold until the final bell"):lab.External?TEXT("Street camera"):TEXT("Twin Houses   /   West side"),
        left+19,85,18,Fade,Regular,0,259,alpha);

    if(trial.live)
    {
        const int seconds=FMath::CeilToInt32(state.clock);
        const uint32 shade=h.owner==0?Ally:h.owner==1?Foe:Ivory;
        const auto desc=h.bodies[0]&&h.bodies[0]==h.bodies[1]?TEXT("CONTESTED"):name(h.owner);
        Rect(CX-176,36,352,70,Ink,.839f);
        Type(desc,CX-154,51,23,shade,Caps);
        Type(state.phase==Overtime?FString(TEXT("OVERTIME")):FString::Printf(TEXT("%d:%02d"),seconds/60,seconds%60),
            CX+155,47,28,Ivory,Mono,1,120);
        Rect(CX-154,86,308,5,Bar);
        Rect(CX-154,86,308.f*(float(h.ticks)/Occupation::Hold),5,h.taking==1?Foe:Ally);
        if(seated && !Volga::Breakage::Inside(p.pos) && p.aim<.38)
            Destination({0.,-17.94,1.55},TEXT("HOUSE 17"),shade,1,true,.73f);
    }
    const bool locked=trial.live&&trial.sortieUsed;
    const bool spent=trial.live&&trial.chargeUsed;
    if(trial.busy)
    {
        const auto title=trial.target.source==Volga::Breakage::Source::Charge?TEXT("SATCHEL"):
            trial.target.source==Volga::Breakage::Source::Dive?TEXT("STUKA"):TEXT("LIGHT BOMBER");
        const double remains=FMath::Max(0.,-lab.Clock);
        ribbon(right-329,36,329,remains>0.?FString::Printf(TEXT("%s   %.1f s"),title,remains):FString(TEXT("DEBRIS FALLING")),remains<2.?Foe:Brass);
        if(!trial.live)
            ribbon(right-329,79,329,FString::Printf(TEXT("%d WOUNDED    %d KILLED"),trial.injuries,trial.buried),Silver);
    }
    else if(lab.Area)
        ribbon(right-381,36,381,TEXT("LMB   Confirm     RMB   Cancel"),Brass);
    else if(!lab.External || !trial.live)
    {
        if(!locked)ribbon(right-337,36,337,TEXT("5   Stuka      7   Light bomber"),Ivory);
        if(!spent && !lab.External)ribbon(right-337,locked?36:79,337,TEXT("6   Plant satchel at wall"),Fade);
    }
    if(seated && (lab.Area || (trial.busy && lab.Clock<0. &&
        trial.target.source==Volga::Breakage::Source::Pair)))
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
                Type(TEXT("TWO BOMBS    /    4.5 m"),now.X,now.Y-43,18,Ivory,Mono,.5f,285,1,true);
            }
        }
        else ribbon(CX-195,CY+55,390,TEXT("Aim at the front of House 17"),Brass);
    }
    if(lab.Hint>0.)ribbon(CX-332,CY+126,664,lab.Status,Brass);
    if(!trial.live && !lab.Area && p.aim<.3)
    {
        const float bottom=lab.External?H-89:123;
        const float start=lab.External?CX-346:left;
        ribbon(start,bottom,692,TEXT("V  View    F5  Reset    F6  Shuffle    F7  Fight bots    F8  HUD"),Silver);
    }
    if(G.Preferences.Stats)Stats();
}
}
