#include "Desk/Print.h"
#include "Desk/HouseSite.h"
#include "GameFramework/PlayerController.h"

namespace Dispatch
{
using namespace Paper;
using namespace Volga::Play;
namespace
{
FString Upper(const char* text){return FString(UTF8_TO_TCHAR(text)).ToUpper();}
FString TimeLeft(double remaining)
{
    int seconds=FMath::CeilToInt32(remaining);
    return FString::Printf(TEXT("%d:%02d"),seconds/60,seconds%60);
}
FString Deployment(const Device& relay)
{
    if(relay.Exists())
        return FString::Printf(TEXT("RELAY %s   /   %d"),relay.jammed?TEXT("JAMMED"):TEXT("LIVE"),relay.uses);
    if(relay.lock>0.)return FString::Printf(TEXT("RELAY   /   %ds"),FMath::CeilToInt32(relay.lock));
    return TEXT("LAY RELAY");
}
}
bool FPrint::Project(Volga::Vec pos,FVector2D& point)
{
    const FVector ray=G.Stage->Angle.UnrotateVector(Unreal(pos)-G.Stage->Eye*.01);
    if(ray.X<.03)return false;
    const double focal=(CY*16./9.)/FMath::Tan(FMath::DegreesToRadians(G.FOV*.5f));
    point={CX+ray.Y*focal/ray.X,CY-ray.Z*focal/ray.X};
    return true;
}
void FPrint::Destination(Volga::Vec pos,const FString& title,uint32 color,int glyph,bool clamp,float opacity)
{
    FVector2D point;
    const bool front=Project(pos,point);
    constexpr float top=129.f;
    const bool side=!front||point.X<X+74||point.X>W-X-74||point.Y<top||point.Y>H-171;
    const auto dir=pos-Metres(G.Stage->Eye*.01);
    const double diff=Volga::Wrap(dir.Heading()-G.Stage->Angle.Yaw*Volga::Deg);
    if(side)
    {
        if(!clamp)return;
        const auto d=FMath::Abs(diff);
        if(d<.19)point={CX+diff*CX,dir.z>0?top:H-181.};
        else point={diff<0?X+80.:W-X-80.,CY-47.5*FMath::Cos(diff)};
    }
    const float x=float(point.X),y=float(point.Y);
    const bool tight=(point-FVector2D(CX,CY)).SizeSquared()<9200.;
    if(tight&&G.Picture->display.men[G.Slot].aim>.72)return;
    const float alpha=(tight?.33f:1.f)*opacity;
    const float r=glyph==2?5.f:glyph==0?14.f:10.5f;
    if(side)
    {
        const float s=diff<0?-1.f:1.f;
        for(int i:{-1,1})
            if(FMath::Abs(diff)<.19)
                Stroke(x+i*6,y+(dir.z>0?-1:1)*(r+5),x,y+(dir.z>0?-1:1)*(r+11),color,2.65f,alpha);
            else Stroke(x+s*(r+8),y+7*i,x+s*(r+15),y,color,3,alpha);
    }
    if(glyph==0)
    {
        Rect(x-17,y-13,34,26,Ink,.815f*alpha);
        Envelope(x,y,r,color,alpha);
    }
    else if(glyph==2)
    {
        for(int sign:{-1,1})
        {
            Stroke(x,y+4,x+r*1.46f*sign,y-3,Ink,4.95f,alpha);
            Stroke(x,y+4,x+r*1.46f*sign,y-3,color,2.93f,alpha);
        }
    }
    else
    {
        Diamond(x,y,r,Ink,5,alpha);Diamond(x,y,r,color,2.76f,alpha);
        Rect(x-2,y-2,4,4,color,alpha);
    }
    if(glyph==2&&title.IsEmpty())return;
    const int metres=FMath::RoundToInt(dir.Length());
    FString tag=title;
    if(glyph!=2)
        tag+=FString::Printf(TEXT("%s%dm"),title.IsEmpty()?TEXT(""):TEXT("  "),metres);
    const float offset=glyph==2?-28.f:r+4.f;
    const float w=FMath::Min(223.f,9.72f*tag.Len()+17.f);
    const float tx=FMath::Clamp(x,X+w*.5f+13.f,W-X-w*.5f-13.f);
    Rect(tx-w*.5f,y+offset,w,22,Ink,(glyph==2?.46f:.746f)*alpha);
    Type(tag,tx,y+offset+2,17,color,Mono,.5f,w-9,alpha,true);
}
void FPrint::Tracker()
{
    const auto& state=G.Picture->display;
    const auto& map=Volga::Block(state.map);
    const int team=Team(G.Slot);
    const auto& side=state.teams[team];
    const auto& player=state.men[G.Slot];
    const auto& news=G.Stage->News;
    const float sight=1.f-float(player.aim)*.63f;
    const bool escort=state.carrier>=0&&Team(state.carrier)==team;
    for(int j=team;j<Players;j+=2)
    {
        const auto& p=state.men[j];
        if(j==G.Slot || !p.Alive() || j==state.carrier)continue;
        const double d=(p.pos-player.pos).Sq();
        Destination(p.pos+Volga::Up*(p.height+.202),d<470.&&player.aim<.4?G.DisplayName(j).ToUpper():FString(),Ally,2,false,sight*.9f+.1f);
    }
    if(side.wire.Exists() && !player.aim && (player.pos-side.wire.pos).Sq()<269.)
        Destination(side.wire.pos+Volga::Up*1.38,side.wire.jammed?TEXT("JAMMED"):TEXT("RELAY"),side.wire.jammed?Foe:Ally,1,false,.71f);
    if(side.ping.duration>0.)
        Destination(side.ping.pos,news.Marker>0?TEXT("CONTACT"):TEXT("MARK"),news.Marker>0?Foe:Ivory,1,true,sight);
    if(!G.Owner.Site->House && state.refresh<=0.)
    {
        if(state.carrier<0)Destination(state.bag+Volga::Up*.935,TEXT("SATCHEL"),Brass,0,true,sight);
        else if(escort)
        {
            if(state.carrier!=G.Slot) Destination(state.men[state.carrier].pos+Volga::Up*1.944,G.DisplayName(state.carrier).ToUpper(),Brass,0,true,sight);
            Destination(map.Desk(team)+Volga::Up*1.73,TEXT("DESK"),Ally,1,state.carrier==G.Slot,sight);
        }
        else if(side.trace.duration>0.)
            Destination(side.trace.pos+Volga::Up*.99,TEXT("SIGNAL"),Foe,0,true,sight*FMath::Min(1.f,float(side.trace.duration)*3.45f));
    }
    if(side.call.delay>0.)
        Destination(side.call.target+Volga::Up*.78,side.call.kind==BarrageCall?TEXT("MORTARS"):TEXT("SMOKE"),Ivory,1,false,sight);
}
void FPrint::Reticle()
{
    const auto& state=G.Picture->display;
    const auto& p=state.men[G.Slot];
    const auto& feedback=G.Stage->News;
    const float a=1.f-float(p.aim);
    if(p.change<=0 && p.load<=0 && !p.running && !p.Climbing() && !p.aid)
    {
        const float gap=p.kit>=SmokeCall?10.f:float(5.8+p.suppressed*6.+p.pitchKick*44.+std::sqrt(p.velocity.FlatSq())*1.323);
        for(int sign:{-1,1})
        {
            const float inner=gap*sign,outer=inner+sign*5.55f;
            for(int j:{0,1})
            {
                const float thick=j?1.61f:3.11f,alpha=j?.897f:.471f;
                const uint32 ink=j?Ivory:Ink;
                Stroke(CX+inner,CY,CX+outer,CY,ink,thick,alpha*a);
                Stroke(CX,CY+inner,CX,CY+outer,ink,thick,alpha*a);
            }
        }
        if(p.kit>=SmokeCall)
        {
            Volga::Vec point;
            const auto result=SupportTarget(*G.Owner.Site->Land,state,G.Slot,point);
            const bool available=result==Refusal::Accepted;
            const bool shell=p.kit==BarrageCall;
            const uint32 shade=available?Brass:Foe;
            Diamond(CX,CY,6.76f,shade);
            FString text=available?FString::Printf(TEXT("LMB   %s   /   %dm"),shell?TEXT("MORTARS"):TEXT("SMOKE"),
                FMath::RoundToInt32((point-p.pos).Length())):Upper(Volga::Play::Hint(result));
            const float span=FMath::Min(594.f,12.6f*text.Len()+29.f);
            Rect(CX-span*.5f,CY+27,span,34,Ink,.827f);
            Type(text,CX,CY+35,18,shade,Mono,.5,span-18,1,true);
        }
    }
    if(feedback.Hit>0.)
    {
        for(int sign:{-1,1})for(int vert:{-1,1})
        {
            const float outer=feedback.Fatal?17.f:12.1f;
            const float fade=FMath::Min(1.f,float(feedback.Hit*14.));
            Stroke(CX+sign*6.f,CY+vert*6.f,CX+sign*outer,CY+vert*outer,Ink,4.f,.66f*fade);
            Stroke(CX+sign*6.f,CY+vert*6.f,CX+sign*outer,CY+vert*outer,feedback.Fatal?Low:Ivory,2.4f,fade);
        }
    }
    if(feedback.Flinch>0.)
    {
        const double angle=feedback.HurtAngle-G.Stage->Angle.Yaw*Volga::Deg;
        for(int i=-7;i<7;++i)
        {
            const auto d=angle+i*.045;
            Stroke(CX+107*FMath::Sin(d),CY-107*FMath::Cos(d),CX+107*FMath::Sin(d+.046),CY-107*FMath::Cos(d+.046),
                Low,5.3f,FMath::Min(1.f,float(feedback.Flinch*4.59))*(1.f-.078f*FMath::Abs(i)));
        }
    }
    float threat=6.85f;
    for(const auto& bomb:state.charges)
    {
        if(bomb.time<=0. || bomb.owner<0)continue;
        const auto dir=bomb.pos-p.Eye();
        // Leave the sight clear on release. A rebound or a throw that
        // finishes at the thrower's feet still gets the normal warning.
        if(bomb.owner==G.Slot && !bomb.rest && bomb.time>FragDelay-.82 &&
            dir.Dot(bomb.velocity)>=0.)continue;
        const float d=dir.Length();
        if(d>threat||!G.Owner.Site->Land->scene.Clear(p.Eye(),bomb.pos,.111))continue;
        threat=d;
        const double angle=dir.Heading()-p.yaw;
        const float x=CX+132.f*FMath::Sin(angle),y=CY-132.f*FMath::Cos(angle);
        const auto ink=bomb.time<1.2?Low:Brass;
        Rect(x-15,y-15,30,30,Ink,.846f);Diamond(x,y,17,ink,2.4f);
        Type(TEXT("!"),x,y-10,20,ink,Bold,.5f);
    }
    if(G.Stage->Danger>0.||threat<6.85f)
    {
        Rect(CX-113,CY-197,226,34,Ink,.87f);
        Type(threat<6.85?TEXT("GRENADE"):TEXT("INCOMING MORTARS"),CX,CY-190,20,Low,Caps,.5,220);
    }
}
void FPrint::Combat()
{
    const auto& state=G.Picture->display;
    const auto& me=state.men[G.Slot];
    const auto& team=state.teams[Team(G.Slot)];
    const auto& news=G.Stage->News;
    const bool leader=Class(G.Slot)==Leader;
    const auto& weapon=Weapons[Gun(G.Slot,me.kit)];
    const bool gun=me.kit<=Secondary,call=me.kit>=SmokeCall;
    const float bottom=H-41,l=X+49,r=W-X-49;
    const float aim=1.f-float(me.aim)*.54f;
    const uint32 life=me.hp<=38?Low:Ivory;
    FadeRect(0,H-197,W,197,Ink,0,.694f*aim,true);
    Rect(l,bottom-2,183,5,Bar,.96f*aim);
    Rect(l,bottom-2,1.83f*me.hp,5,life,aim);
    for(int i=1;i<4;++i)Rect(l+i*45.75f,bottom-2,2,5,Ink,aim);
    Cross(l+10,bottom-28,9,life);
    Type(FString::FromInt(me.hp),l+30,bottom-45,32,life,Bold,0,77,aim,true);
    const TCHAR* pose=me.Climbing()?TEXT("VAULT"):me.Down()?TEXT("PRONE"):me.Low()?TEXT("CROUCH"):me.running?TEXT("RUN"):TEXT("UPRIGHT");
    Type(pose,l+183,bottom-37,17,Silver,Label,1,90,aim,true);
    if(me.Safe()||state.InHome(G.Slot))
        Type(state.InHome(G.Slot)?TEXT("SAFE    /    NO FIRE"):TEXT("SPAWN GUARD"),l,bottom-75,16,Ally,Label,0,215,aim,true);
    else if(me.dressing && me.hp<100)
        Type(TEXT("[F]  BANDAGE"),l,bottom-75,17,Brass,Label,0,211,aim,true);
    if(me.aim>.01 || me.breath<.96)
    {
        Rect(CX-70,bottom-2,140,3,Bar);
        Rect(CX-70,bottom-2,140.f*me.breath,3,me.steady?Ally:Silver);
        if(me.aim>.25)Type(me.steady?TEXT("STEADY"):me.breath<.237?TEXT("RECOVER"):G.Preferences.Guides?TEXT("SHIFT    STEADY"):TEXT(""),CX,bottom-33,16,me.steady?Ally:Silver,Label,.5,223,.86f,true);
    }
    if(leader)
    {
        const auto& post=team.wire;
        Type(FString(TEXT("[B]  "))+Deployment(post),l+231,bottom-43,17,post.jammed?Foe:Ally,Mono,0,233,aim,true);
        Type(FString::Printf(TEXT("%d SUPPLY     [4] SMOKE    %s"),team.bank,(team.mortarSpent||G.Owner.Site->House)?TEXT(""):TEXT("[5] MORTARS")),l+231,bottom-16,17,Silver,Mono,0,391,aim,true);
    }
    else
    {
        Emblem(l+242,bottom-22,Class(G.Slot),Ivory);
        Type(Upper(Roles[Class(G.Slot)]),l+270,bottom-32,19,Silver,Label,0,260,aim,true);
    }
    const FString name=call?(me.kit==SmokeCall?TEXT("SMOKE"):TEXT("MORTARS")):
        me.kit==Bomb?(Team(G.Slot)?TEXT("F1 GRENADE"):TEXT("M24 GRENADE")):Upper(weapon.name);
    const int count=call?team.bank:me.ammo[me.kit];
    const uint32 tint=!count?Low:gun&&count<=(weapon.clip/5)?Brass:Ivory;
    Type(name,r-181,bottom-41,22,Ivory,Bold,1,212,aim,true);
    Type(FString::Printf(TEXT("G   %d   FRAG"),me.ammo[Bomb]),r-181,bottom-15,16,me.kit==Bomb?Brass:Silver,Mono,1,185,aim,true);
    Rect(r-159,bottom-48,2,50,Silver,.53f*aim);
    Type(FString::FromInt(count),r-75,bottom-52,51,tint,Bold,1,81,aim,true);
    Type(call?FString(TEXT("SUP")):gun?FString::Printf(TEXT("/ %d"),me.reserve[me.kit]):FString(TEXT("LEFT")),r,bottom-25,21,Silver,Mono,1,65,aim,true);
    FString hint;
    double progress=-1.;
    if(me.aid>0.){hint=TEXT("BANDAGING");progress=me.aid/2.45;}
    else if(me.load>0.){hint=TEXT("RELOADING");progress=1.-me.load/weapon.reload;}
    else if(news.Alert>0.)hint=news.Notice;
    else if(me.throwing){hint=me.underhand?TEXT("RELEASE    SHORT TOSS"):TEXT("RELEASE    THROW");progress=me.arm/FullThrow;}
    else if(gun&&!count)hint=me.reserve[me.kit]?TEXT("R    RELOAD"):TEXT("OUT OF AMMO    /    SWITCH WEAPON");
    else if(G.Preferences.Guides && me.kit==Bomb)hint=TEXT("Hold for power    /    LMB   Throw     RMB   Short toss");
    else if(call)
        hint=team.call.cool>0.?FString::Printf(TEXT("Radio ready in %d seconds"),FMath::CeilToInt32(team.call.cool)):FString(me.kit==SmokeCall?TEXT("SMOKE   35 SUP    /    1   Cancel"):TEXT("MORTARS   90 SUP    /    1   Cancel"));
    if(!hint.IsEmpty())
    {
        const float span=FMath::Clamp(10.61f*hint.Len()+51.f,223.f,620.f);
        Rect(CX-span*.5f,bottom-120,span,38,Ink,.817f);
        if(progress>=0.)Rect(CX-span*.5f,bottom-84,span*progress,3,Brass);
        Type(hint,CX,bottom-111,20,Ivory,Bold,.5,span-25);
    }
}
void FPrint::Casualty()
{
    const auto& state=G.Picture->display;
    const auto& side=state.teams[Team(G.Slot)];
    const auto& me=state.men[G.Slot];
    const auto& news=G.Stage->News;
    const double remaining=me.knocked;
    const bool out=remaining<=ReturnTime;
    if(out)Rect(0,0,W,H,Ink,FMath::Clamp(float((ReturnTime-remaining)*1.68),0.f,.941f));
    FadeRect(0,H-324,W,324,Ink,0,.956f,true);
    const bool relay=!me.preferHome && side.wire.Exists() && !side.wire.jammed;
    Type(news.Downed.IsEmpty()?TEXT("CASUALTY"):news.Downed,CX,H-235,18,Foe,Label,.5,688,1,true);
    Type(FString::Printf(TEXT("%s%d"),out?TEXT("Reinforcing in "):TEXT("Killed in action   /   "),FMath::CeilToInt32(remaining-(out?0.:ReturnTime))),
        CX,H-198,38,Ivory,Bold,.5f,742,1,true);
    Rect(CX-186,H-134,372,4,Bar);
    Rect(CX-186,H-134,372*(1.-(remaining-(out?0.:ReturnTime))/(out?ReturnTime:DownTime)),4,out?Ally:Brass);
    Type(relay?TEXT("FIELD RELAY"):TEXT("HOME GUARD"),CX,H-103,20,relay?Ally:Ivory,Label,.5f,500,1,true);
    const TCHAR* detail=me.preferHome?TEXT("[SPACE]   Prefer a safe relay"):!side.wire.Exists()?TEXT("No relay deployed    /    [SPACE]   Always use home"):side.wire.jammed?TEXT("Relay jammed    /    Automatic fallback"):TEXT("[SPACE]   Switch to home guard");
    Type(detail,CX,H-68,19,Silver,Regular,.5f,707);
}

void FPrint::MatchHud()
{
    const auto& state=G.Picture->display;
    const int team=Team(G.Slot);
    const auto& side=state.teams[team];
    const auto& me=state.men[G.Slot];
    const auto& news=G.Stage->News;
    const auto& stage=*G.Stage;
    if(stage.InCloud>0.) Rect(0,0,W,H,0x96958d,float(stage.InCloud)*.98f);
    if(stage.Whitening>0.) Rect(0,0,W,H,Ivory,float(stage.Whitening));
    const float stress=FMath::Min(.66f,float(me.suppressed*.469+news.Pressure*.35+news.Red*.537));
    if(stress>.002f)
    {
        const uint32 ink=news.Red>0.?0x680e08:Ink;
        FadeRect(0,0,W*.234f,H,ink,stress,0);FadeRect(W*.766f,0,W*.234f,H,ink,0,stress);
        FadeRect(0,0,W,H*.256f,ink,stress,0,true);FadeRect(0,H*.744f,W,H*.256f,ink,0,stress,true);
    }
    if(G.Owner.Site->House && G.Owner.Site->House->Area){StrikeMap();return;}
    if(G.Clean)return;
    if(G.Guide){Instructions(true);return;}
    if(G.Roster){Roster(false);return;}
    if(G.Owner.Site->House){House();return;}
    if(G.MapOpen){Map();return;}
    const bool wait=state.phase==Muster;
    const float left=X+46;
    const float aim=1.f-float(me.aim)*.48f;
    FadeRect(0,0,W,153,Ink,.571f*aim,0,true);
    Rect(CX-144,29,288,47,Ink,.782f*aim);
    for(int i:{0,1})
    {
        const float s=i?1.f:-1.f;
        Type(FString::FromInt(state.teams[i^team].score),CX+s*78,38,27,i?Foe:Ally,Bold,.5f,52,aim);
        for(int n=0;n<Goal;++n)
            Rect(CX+s*(97+14*n)-5,49,10,8,n<state.teams[i^team].score?i?Foe:Ally:Border,aim);
    }
    Type(wait?TEXT("READY"):TimeLeft(state.clock),CX,40,24,state.phase==Overtime?Brass:Ivory,Mono,.5f,82,aim);
    if(state.phase==Overtime)Type(TEXT("SUDDEN DEATH"),CX,86,18,Brass,Label,.5f,210,aim,true);
    Envelope(left+14,52,14,Brass,aim);
    Type(Upper(Objective(state,G.Slot)),left+44,41,21,Ivory,Caps,0,374,aim,true);
    FString objective;
    if(state.refresh>0.)objective=FString::Printf(TEXT("%s   /   %ds"),*Upper(state.Place()),FMath::CeilToInt32(state.refresh));
    else if(state.carrier<0)objective=state.loose>0.?TEXT("DROPPED"):Upper(state.Place());
    else if(state.carrier==G.Slot)objective=TEXT("SIGNAL TRANSMITTING");
    else if(Team(state.carrier)==team)objective=G.DisplayName(state.carrier).ToUpper();
    else objective=side.trace.duration>0.?TEXT("SIGNAL INTERCEPTED"):TEXT("LISTENING");
    Type(objective,left+44,72,17,Brass,Label,0,354,aim,true);
    if(G.Preferences.Guides && !me.aim)
        Type(G.Online?TEXT("M  MAP    X  MARK    V  TALK    H  HELP"):TEXT("M  MAP    X  MARK    TAB  TEAM    H  HELP"),
            W-left,42,16,Silver,Mono,1,412,.92f,true);
    int n=0;
    for(const auto& hit:news.Feed)
    {
        if(hit.Left<=0.)continue;
        const float x=W-left,y=84+(n++)*30;
        const float opacity=FMath::Min(1.f,float(hit.Left*2.4))*aim;
        FadeRect(x-295,y,307,27,Ink,0,.77f*opacity);
        Type(hit.Who,x-181,y+5,16,hit.Side==team?Ally:Foe,Mono,1,77,opacity,true);
        Type(hit.How,x-123,y+5,16,hit.Head?Brass:Silver,Mono,.5f,99,opacity,true);
        Type(hit.Whom,x,y+5,16,hit.Victim==team?Ally:Foe,Mono,1,70,opacity,true);
    }
    if(!me.Alive()){Casualty();return;}
    Tracker();
    if(!wait){Reticle();Combat();}
    if(wait || news.Banner>0.)
    {
        const FString title=wait?FString::Printf(TEXT("DISPATCH    /    %d"),FMath::CeilToInt32(state.clock)):news.Signal;
        const FString detail=wait?TEXT("Bring three satchels back to your desk. Run over a satchel to pick it up."):news.Detail;
        const float opacity=wait?1.f:aim*FMath::Min(1.f,float(news.Banner)*3.4f);
        const float y=wait?CY-162:133;
        const float width=wait?739.f:618.f;
        FadeRect(CX-width*.5f,y,width*.5f,82,Ink,0,.861f*opacity);
        FadeRect(CX,y,width*.5f,82,Ink,.861f*opacity,0);
        Type(title,CX,y+7,27,Brass,Caps,.5,width-57,opacity,true);
        Type(detail,CX,y+43,20,Ivory,Regular,.5,width-21,opacity,true);
    }
}
}
