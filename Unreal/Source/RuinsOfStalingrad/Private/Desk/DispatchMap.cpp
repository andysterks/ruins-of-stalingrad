#include "Desk/Print.h"
#include "Desk/HouseSite.h"
#include "Engine/Texture2D.h"

namespace Dispatch
{
using namespace Paper;
using namespace Volga::Play;
namespace
{
FString Word(const char* s){return FString(UTF8_TO_TCHAR(s)).ToUpper();}
}
void FFieldScene::Chart()
{
    if(!Site->Land || !FApp::CanEverRender())return;
    const auto& world=*Site->Land;
    const auto& map=world.Info();
    // A ground-floor survey of the exact same sweep grid used by match movement.
    // A high passage stays open underneath a balcony or a footbridge.
    const int w=FMath::CeilToInt(8.*map.depth),h=FMath::CeilToInt(4.*(map.east-map.west));
    TArray<FColor> pixels;
    pixels.SetNumUninitialized(w*h);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x)
    {
        const double north=map.east-(y+.5)/h*(map.east-map.west),east=((x+.5)*2./w-1.)*map.depth;
        const auto column=world.floor.Room({north,east,.0},.73,.128);
        const double height=column.ceiling-column.floor;
        auto& dot=pixels[y*w+x];
        if(column.floor<-1.5 || column.floor>.704 || height<.691)
            dot=FColor(17,29,33);
        else if(height<1.73 || column.floor>.29)dot=FColor(52,69,69);
        else if(column.ceiling<11.) dot=FColor(78,94,92);
        else dot=FColor(97,112,107);
        if(x>0 && y>0 && dot.R>60 && (pixels[y*w+x-1].R<31||pixels[(y-1)*w+x].R<31))dot=FColor(139,148,134);
    }
    auto* plan=UTexture2D::CreateTransient(w,h,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(pixels.GetData()),w*h*4));
    if(!plan)return;
    Plan.Reset(plan);
    plan->SRGB=true;
    plan->Filter=TF_Nearest;
    plan->UpdateResource();
}
void FPrint::Map()
{
    const auto& state=G.Picture->display;
    const auto& map=Volga::Block(state.map);
    const int team=Team(G.Slot);
    const auto& side=state.teams[team];
    const float l=CX-653,t=CY-390;
    Rect(0,0,W,H,Ink,.62f);
    Rect(l,t,1306,780,Base,.976f);
    const float scale=FMath::Min(833.f/(2*map.depth),661.f/(map.east-map.west));
    const float w=scale*2.f*map.depth,h=scale*(map.east-map.west);
    const float ox=l+450-w*.5f,oy=t+382-h*.5f;
    if(G.Stage->Plan)
        Canvas.K2_DrawTexture(G.Stage->Plan.Get(),{ox*Scale,oy*Scale},{w*Scale,h*Scale},{0.,0.},{1.,1.},FLinearColor::White);
    Edge(ox-1,oy-1,w+2,h+2,Soft);
    auto at=[&](Volga::Vec p){return FVector2D(ox+w*.5+p.y*scale,oy+(map.east-p.x)*scale);};
    for(double yy=0.;yy<=map.depth;yy+=10.)
        for(int sign:{-1,1})
        {
            if(!yy&&sign<0)continue;
            const float x=ox+w*.5f+yy*scale*sign;
            Rect(x,oy,1,h,Ink,.266f);
        }
    for(double xx=map.west;xx<=map.east;xx+=10.)Rect(ox,oy+(xx-map.west)*scale,w,1,Ink,.256f);
    auto label=[&](FVector2D p,const FString& msg,uint32 ink,float dy=12.f)
    {
        const float span=FMath::Clamp(10.34f*msg.Len()+12.f,62.f,234.f);
        const float x=FMath::Clamp(float(p.X),ox+.5f*span-17.f,ox+w-.5f*span+17.f);
        Rect(x-span*.5f,p.Y+dy,span,22,Ink,.903f);
        Type(msg,x,p.Y+dy+2,17,ink,Mono,.5f,span-9);
    };
    for(int j=0;j<3;++j)
    {
        const auto q=at(map.pickups[j]);
        const bool now=j==state.parcel && state.carrier==-1 && state.loose<=0.;
        if(!now)
        {
            Diamond(q.X,q.Y,5.4f,Silver,1.49f,.75f);
            Type(Word(map.places[j]),q.X,q.Y+11,15,Silver,Mono,.5f,169,.77f,true);
        }
    }
    for(int i:{0,1})
    {
        const auto base=at(map.Home(i)),desk=at(map.Desk(i));
        const uint32 color=i==team?Ally:Foe;
        Rect(base.X-19,base.Y-17,38,34,Ink,.898f);
        Emblem(base.X,base.Y,0,color);
        label(base,i==team?TEXT("HOME"):TEXT("ENEMY"),color,20);
        Diamond(desk.X,desk.Y,14.f,Ink,6.f);
        Diamond(desk.X,desk.Y,14.f,color,3.f);
        label(desk,TEXT("DESK"),color,-40);
    }
    if(side.wire.Exists())
    {
        const auto p=at(side.wire.pos);
        Rect(p.X-9,p.Y-9,18,18,Ink);Edge(p.X-8,p.Y-8,16,16,Ally);
        label(p,side.wire.jammed?TEXT("JAMMED"):TEXT("RELAY"),side.wire.jammed?Foe:Ally);
    }
    if(side.ping.duration>0.)
    {
        const auto q=at(side.ping.pos);
        Diamond(q.X,q.Y,11.1f,Ivory,2.45f);
        label(q,TEXT("MARK"),Ivory);
    }
    for(int i=team;i<Players;i+=2)
    {
        const auto& m=state.men[i];
        if(!m.Alive())continue;
        const auto pos=at(m.pos);
        const auto dir=Volga::Direction(m.yaw),right=dir.Right();
        const auto p=[&](Volga::Vec v){return pos+FVector2D(v.y,-v.x);};
        for(int sign:{-1,1})
        {
            const auto a=p(dir*13.),b=p(right*(8*sign)-dir*7.);
            Stroke(a.X,a.Y,b.X,b.Y,Ink,8);
            Stroke(a.X,a.Y,b.X,b.Y,i==G.Slot?Ivory:Ally,4);
        }
        if(state.carrier!=i)label(pos,i==G.Slot?TEXT("YOU"):G.DisplayName(i).ToUpper(),i==G.Slot?Ivory:Ally);
    }
    const bool enemy=state.carrier>=0&&Team(state.carrier)!=team;
    if(!enemy||side.trace.duration>0.)
    {
        const auto pos=at(enemy?side.trace.pos:state.bag);
        Rect(pos.X-19,pos.Y-16,38,32,Ink,.926f);
        Envelope(pos.X,pos.Y,14,enemy?Foe:Brass);
        label(pos,enemy?TEXT("SIGNAL"):state.carrier>=0?TEXT("COURIER"):state.refresh>0.?TEXT("NEXT"):TEXT("SATCHEL"),enemy?Foe:Brass,19);
    }
    if(side.call.delay>0.)
    {
        const auto p=at(side.call.target);
        Diamond(p.X,p.Y,21,Brass,2.11f);
        label(p,side.call.kind==SmokeCall?TEXT("SMOKE"):TEXT("MORTARS"),Brass,22);
    }
    Rect(ox,t+745,scale*10.f,2,Ivory);
    Type(TEXT("10 m"),ox+scale*10.f+17,t+736,18,Silver,Mono);
    Type(TEXT("N"),ox+w-10,oy-34,18,Ivory,Bold,.5);
    const float a=l+908;
    Rect(a-33,t+48,1,674,Border);
    Type(TEXT("GROUND PLAN     /     1942"),a,t+57,17,Brass,Label);
    Type(Word(map.name),a,t+98,34,Ivory,Caps,0,348);
    Type(Word(Objective(state,G.Slot)),a,t+170,21,Ivory,Bold,0,352);
    Type(FString::Printf(TEXT("SCORE     %d  /  %d       GOAL   %d"),side.score,state.teams[1-team].score,Goal),a,t+208,18,Silver,Mono);
    Rect(a,t+262,347,1,Border);
    Envelope(a+14,t+308,12,Brass);
    Diamond(a+14,t+360,12,Ally,2.35f);
    Rect(a+6,t+404,16,16,Ally);
    Diamond(a+14,t+464,10,Ivory);
    Envelope(a+14,t+516,12,Foe);
    const TCHAR* legend[]={TEXT("Dispatch satchel"),TEXT("Your filing desk"),TEXT("Reinforcement relay"),TEXT("Squad mark"),TEXT("Last intercepted signal")};
    for(int i=0;i<5;++i)Type(legend[i],a+58,t+297+i*52,22,Silver);
    Rect(a,t+573,347,1,Border);
    Type(TEXT("Run over the satchel to take it."),a,t+607,20,Ivory,Regular,0,348);
    Type(TEXT("Return it to your team's desk."),a,t+640,20,Ivory,Regular,0,348);
    Type(TEXT("[M]    CLOSE MAP"),a,t+707,19,Brass,Label);
}
void FPrint::Squads(float l,float t,float w,bool deliveries)
{
    const auto& game=G.Picture->display;
    const int team=Team(G.Slot);
    const TCHAR* headers[]={TEXT("DELIVERIES"),TEXT("KILLS"),TEXT("DEATHS"),TEXT("ASSISTS"),TEXT("K/D")};
    const float dx[]={615.f,deliveries?745.f:642.f,deliveries?853.f:781.f,deliveries?966.f:916.f,1081.f};
    for(int k=0;k<2;++k)
    {
        const int side=k^team;
        const uint32 tint=k?Foe:Ally;
        const float y=t+k*208;
        Rect(l+42,y,w-84,37,Wash);
        Rect(l+42,y,4,37,tint);
        Type(Word(Sides[side]),l+60,y+9,18,tint,Caps,0,273);
        Type(TEXT("KIT"),l+364,y+10,17,Silver,Mono);
        for(int j=deliveries?0:1;j<5;++j)Type(headers[j],l+dx[j],y+10,17,j==4?Brass:Silver,Mono,.5f);
        for(int j=0;j<3;++j)
        {
            const int i=j*2+side;
            const auto& s=game.stats[i];
            const int values[]={s.delivered,s.kills,s.deaths,s.assists};
            const bool mine=G.Slot==i;
            const auto ink=mine?Brass:Ivory;
            const float row=y+42+j*47;
            if(mine)
            {
                Rect(l+42,row,w-84,44,Brass,.08f);
                Rect(l+42,row,4,44,Brass);
            }
            Emblem(l+71,row+22,j,tint);
            Type(G.DisplayName(i).ToUpper(),l+111,row+11,21,ink,Bold,0,141);
            Type(mine?TEXT("YOU"):G.Human(i)?TEXT("PLAYER"):TEXT("BOT"),l+268,row+13,17,mine?ink:Fade,Label,0,81);
            Type(Word(Roles[j]),l+364,row+12,18,Silver,Mono,0,deliveries?175:205);
            for(int n=deliveries?0:1;n<4;++n)
                Type(FString::FromInt(values[n]),l+dx[n],row+10,22,values[n]&&n==0?Brass:ink,Mono,.5f);
            const auto ratio=s.deaths?FString::Printf(TEXT("%.2f"),double(s.kills)/s.deaths):FString(TEXT("--"));
            Type(ratio,l+dx[4],row+10,22,s.deaths?ink:Fade,Mono,.5f,95);
            Rect(l+42,row+45,w-84,1,Bar,.58f);
        }
    }
}

void FPrint::Roster(bool end)
{
    const auto& game=G.Picture->display;
    const int team=Team(G.Slot),winner=game.winner;
    const auto& us=game.teams[team];
    const auto& them=game.teams[1-team];
    const float l=CX-592,t=CY-354,w=1184;
    Rect(0,0,W,H,Ink,.677f);
    Rect(l,t,w,708,Base,.975f);
    const auto color=!end?Brass:winner<0?Silver:team==winner?Ally:Foe;
    Rect(l,t,w,4,color);
    const bool houses=G.HoldMode && G.Owner.Site->House!=nullptr;
    Type(houses?FString(TEXT("TWIN HOUSES     /     CAPTURE AND HOLD")):
        Word(Volga::Block(G.Map).name)+TEXT("     /     DISPATCH"),l+43,t+34,17,Brass,Label);
    const TCHAR* title=end?(winner<0?TEXT("Stalemate"):winner==team?TEXT("Victory"):TEXT("Defeat")):TEXT("Squad report");
    Type(title,l+43,t+69,52,Ivory,Bold);
    if(houses)
    {
        const auto& h=G.Owner.Site->House->Trial.house;
        Type(FString::Printf(TEXT("House %d"),Volga::Breakage::Number(h.goal)),l+w-43,t+48,35,Ivory,Bold,1);
        Type(h.owner<0?TEXT("NEUTRAL"):h.owner?TEXT("SOVIET CONTROL"):TEXT("GERMAN CONTROL"),
            l+w-43,t+101,18,h.owner<0?Fade:h.owner==team?Ally:Foe,Label,1);
    }
    else
    {
        Type(FString::Printf(TEXT("%d"),us.score),l+w-159,t+54,58,Ally,Bold,.5);
        Type(TEXT("/"),l+w-111,t+66,39,Border,Bold,.5);
        Type(FString::Printf(TEXT("%d"),them.score),l+w-63,t+54,58,Foe,Bold,.5);
    }
    Squads(l,t+157,w,!houses);
    if(houses && !end)SupportReport(CX+337,t+579);
    if(end)
    {
        Button(l+41,t+609,221,59,G.Online?TEXT("Leave room"):TEXT("Main menu"),EAction::Return);
        Button(l+w-398,t+609,356,59,!G.Host()?TEXT("Waiting for host"):G.Online?TEXT("Return to room   [Enter]"):TEXT("Play again   [Enter]"),EAction::Rematch,true,0,!G.Host());
    }
    else
    {
        Type(TEXT("[TAB]    BACK       --  NO DEATHS"),l+42,t+626,19,Brass,Label);
        Type(G.Online?TEXT("[C]   COPY ROOM CODE"):TEXT("OFFLINE     /     AGAINST BOTS"),l+w-42,t+626,18,Silver,Label,1);
    }
}
}
