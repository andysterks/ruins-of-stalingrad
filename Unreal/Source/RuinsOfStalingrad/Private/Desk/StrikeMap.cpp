#include "Desk/Print.h"
#include "Desk/HouseSite.h"
#include "Desk/StrikeChart.h"
#include "Engine/Texture2D.h"

namespace Dispatch
{
using namespace Paper;
using namespace Volga::Play;
using namespace Volga::Breakage;

void FPrint::StrikeMap()
{
    using Chart=FStrikeChart;
    const auto& lab=*G.Owner.Site->House;
    const auto& trial=lab.Trial;
    const auto& state=G.Picture->display;
    const auto& me=state.men[G.Slot];
    const int team=Team(G.Slot);
    const auto& friends=state.teams[team];
    const bool bomb=lab.MapAircraft==Source::Pass;
    const bool ready=trial.AirReady(team) && !trial.busy;
    const bool inbound=trial.busy && Team(trial.author)==team &&
        trial.target.source!=Source::Charge && lab.Clock<0.;
    const auto& map=lab.Site->Land->Info();
    const auto at=[&](Volga::Vec p){return FVector2D(CX,CY)+Chart::At(p);};
    const float unit=Chart::Meter;
    const auto corner=at({map.east,-map.depth,0.});
    const float x=corner.X,y=corner.Y,w=2.f*unit*map.depth,h=unit*(map.east-map.west);
    const float left=CX+Chart::Left,right=left+Chart::Width;
    Rect(0,0,W,H,Ink,.66f);
    Rect(CX-693,CY-412,1386,824,Base,.984f);
    Edge(CX-693,CY-412,1386,824,Border);
    Rect(CX+311,CY-411,1,822,Border,.75f);
    Type(TEXT("TWIN HOUSES"),x,y-40,21,Ivory,Caps);
    Type(trial.live?TEXT("CAPTURE AND HOLD"):TEXT("SANDBOX"),x+181,y-37,17,Soft,Label);
    if(trial.live)
    {
        const int sec=FMath::Max(0,FMath::CeilToInt32(state.clock));
        const auto clock=state.phase==Overtime?FString(TEXT("OVERTIME")):FString::Printf(TEXT("%d:%02d"),sec/60,sec%60);
        Type(clock,x+w,y-45,27,Ivory,Mono,1);
        const int owner=trial.house.owner;
        Type(FString::Printf(TEXT("HOUSE %d    /    %s"),Number(trial.house.goal),
            owner<0?TEXT("NEUTRAL"):owner==team?TEXT("DEFEND"):TEXT("ATTACK")),
            x+w-153,y-38,17,owner<0?Brass:owner==team?Ally:Foe,Label,1);
    }

    // The original survey is already cached by the scene. Add changed
    // structures, craters and friendly signals, never a live camera feed.
    Rect(x,y,w,h,Wash);
    if(G.Stage->Plan)
        Canvas.K2_DrawTexture(G.Stage->Plan.Get(),{x*Scale,y*Scale},{w*Scale,h*Scale},
            {0.,0.},{1.,1.},FLinearColor::White);
    Rect(x,y,w,h,0x122526,.42f);
    const auto tracks=at({0.,3.42,0.});
    for(float side:{-1.f,1.f})Rect(tracks.X+side*.76f*unit-1,y,2,h,Silver,.43f);
    for(int k=-3;k<=3;++k)
    {
        const auto p=at({k*10.,0.,0.});
        Rect(x,p.Y,w,1,Silver,.137f);
        Rect(x,p.Y,8,1,Ivory,.46f);Rect(x+w-8,p.Y,8,1,Ivory,.46f);
    }
    for(int k=-4;k<=4;++k)
    {
        const auto p=at({0.,k*10.,0.});
        Rect(p.X,y,1,h,Silver,.137f);
        Rect(p.X,y,1,8,Ivory,.46f);Rect(p.X,y+h-8,1,8,Ivory,.46f);
    }
    auto circle=[&](FVector2D p,float r,uint32 color,float thick,bool dashed=false)
    {
        const int count=dashed?64:24;
        auto a=p+FVector2D(r,0.);
        for(int k=1;k<=count;++k)
        {
            const double angle=k*2.*Volga::Pi/count;
            const auto b=p+FVector2D(std::cos(angle)*r,std::sin(angle)*r);
            if(!dashed || k%4)Stroke(a.X,a.Y,b.X,b.Y,color,thick);
            a=b;
        }
    };
    for(const auto& pit:trial.craters)
    {
        const auto p=at(pit.spot);
        const float size=pit.radius*unit;
        circle(p,size*.66f,0x283233,size*.6f);
        circle(p,size*.95f,0x9b8b73,2.f);
    }
    const auto tram=at({5.66,3.42,0.});
    Rect(tram.X-14,tram.Y-57,28,114,Ink);
    Rect(tram.X-10,tram.Y-51,20,102,0x8b6754);
    for(int i=-2;i<=2;++i)Rect(tram.X-10,tram.Y+i*20-1,20,2,Ink,.62f);
    Type(TEXT("TRAM"),tram.X-21,tram.Y-10,15,Ivory,Mono,1,0,.92f,true);

    for(const auto house:Both)
    {
        const bool west=house==West17,objective=trial.live && house==trial.house.goal;
        const auto& body=trial.structures[house];
        const auto loc=[&](double a,double b){return at(Orient(house,{a,b,0.}));};
        const float l=loc(0.,west?Back:Face).X,r=loc(0.,west?Face:Back).X;
        const float top=CY-unit*Bays*Width*.5f,bottom=2*CY-top;
        const auto color=west?0xa86655u:0xbd965au;
        const auto accent=objective?Brass:Silver;
        Rect(l-2,top-2,r-l+4,bottom-top+4,Ink,.95f);
        for(int n=-RadiusInBays;n<=RadiusInBays;++n)
        {
            const float cy=loc(n*Width,0.).Y;
            const float a=cy-unit*Width*.5f;
            for(auto row:Rows)
            {
                const double start=row==Street?Face:row==Hall?Spine:BackSpine;
                const double end=row==Street?Spine:row==Hall?BackSpine:Back;
                const float x1=loc(0.,west?end:start).X,x2=loc(0.,west?start:end).X;
                const bool down=body.Gone(n,Deck,row),open=body.Gone(n,Roof,row);
                Rect(x1+1,a+1,x2-x1-2,float(unit*Width-2),down?0x393e3bu:color,down?1.f:open?.43f:row==Hall?.64f:.9f);
                if(open || down)
                    Stroke(x1+4,a+unit*Width-4,x2-4,a+4,down?Soft:color,2.f,.88f);
                if(row!=Hall && !body.Gone(n,Lower,row))
                {
                    const float edge=(west==(row==Street))?x2-4:x1;
                    Rect(edge,cy-18,4,36,Silver,.5f);
                }
            }
            if(HasPorch(n) && !body.Gone(n,Balcony))
                Rect(west?r:l-17,cy-17,17,34,color,.87f);
        }
        if(objective)
        {
            for(float sx:{-1.f,1.f})for(float sy:{-1.f,1.f})
            {
                const float a=(sx<0?l:r)+sx*6,b=(sy<0?top:bottom)+sy*6;
                Rect(sx<0?a:a-24,b-2,24,4,Brass);
                Rect(a-2,sy<0?b:b-24,4,24,Brass);
            }
        }
        const float mid=(l+r)*.5f;
        Rect(mid-72,top-56,144,37,objective?Brass:Ink,.99f);
        Type(west?TEXT("HOUSE 17"):TEXT("HOUSE 16"),mid,top-48,21,objective?Ink:accent,Caps,.5f);
        Type(west?TEXT("W E S T   Y A R D"):TEXT("E A S T   Y A R D"),loc(0.,-33.).X,CY+86,
            16,Ivory,Label,.5f,165,.84f,true);
    }
    Edge(x,y,w,h,Soft);
    // The bar and compass sit outside the playable rectangle.
    const float base=y+h+29;
    Stroke(x+5,base+8,x+5,base-10,Ivory,2);
    for(float side:{-1.f,1.f})Stroke(x+5+side*6,base-2,x+5,base-11,Ivory,2);
    Type(TEXT("N"),x+22,base-10,18,Ivory,Label);
    Rect(x+65,base-1,unit*10,3,Silver);Rect(x+65,base-6,2,9,Silver);Rect(x+65+unit*10,base-6,2,9,Silver);
    Type(TEXT("10 m"),x+186,base-9,17,Silver,Mono);
    const auto arrow=[&](FVector2D pos,double yaw,uint32 color,float factor)
    {
        const auto v=Volga::Direction(yaw);
        const FVector2D d(v.y,-v.x),s(v.x,v.y);
        for(double side:{-1.,1.})
        {
            const auto tip=pos+d*13.*factor,b=pos+(s*(side*8.6)-d*7.)*factor;
            Stroke(b.X,b.Y,tip.X,tip.Y,Ink,9.f*factor);
        }
        for(double side:{-1.,1.})
        {
            const auto tip=pos+d*13.*factor,b=pos+(s*(side*8.6)-d*7.)*factor;
            Stroke(b.X,b.Y,tip.X,tip.Y,color,4.7f*factor);
        }
    };
    arrow({x+w-425,base},0.,Ivory,.85f);
    Type(TEXT("YOU"),x+w-404,base-9,17,Ivory,Label);
    arrow({x+w-322,base},0.,Ally,.85f);
    Type(TEXT("SQUAD"),x+w-301,base-9,17,Ally,Label);
    Diamond(x+w-194,base,9,Brass,2.5f);
    Type(TEXT("SQUAD MARK"),x+w-173,base-9,17,Brass,Label);
    if(friends.wire.Exists())
    {
        const auto p=at(friends.wire.pos);
        Rect(p.X-8,p.Y-8,16,16,Ink);Edge(p.X-7,p.Y-7,14,14,friends.wire.jammed?Foe:Ally);
        Type(TEXT("RELAY"),p.X,p.Y+10,15,Ally,Mono,.5f,0,1.f,true);
    }
    if(friends.ping.duration>0.)
    {
        const auto p=at(friends.ping.pos);
        Diamond(p.X,p.Y,12.f,Ink,6.f);Diamond(p.X,p.Y,12.f,Brass,2.7f);
    }
    bool near=false;
    for(int i=team;i<Players;i+=2)
    {
        const auto& m=state.men[i];
        if(!m.Alive())continue;
        if(i!=G.Slot)arrow(at(m.pos),m.yaw,Ally,1.f);
        near|=lab.Valid && (lab.Spot-m.pos).FlatSq()<Volga::Square(bomb?9.75:7.15);
    }
    const auto you=at(me.pos);
    circle(you,21.f,Ink,4.f);
    circle(you,21.f,Ivory,2.f);
    arrow(you,me.yaw,Ivory,1.06f);

    // Only the requested circle is visible. Real bomb dispersion is
    // computed on confirmation and never leaks into the preview.
    if(ready && lab.Valid)
    {
        const auto aim=at(lab.Spot);
        const uint32 color=near?Foe:Brass;
        const float radius=bomb?unit*MarkRadius:17.f;
        circle(aim,radius,Ink,5.6f,bomb);
        circle(aim,radius,color,2.8f,bomb);
        for(float dir:{-1.f,1.f})
        {
            Rect(aim.X-1.5f,aim.Y+dir*radius-7,3,14,color);
            Rect(aim.X+dir*radius-7,aim.Y-1.5f,14,3,color);
        }
        Diamond(aim.X,aim.Y,7.f,Ink,5.f);
        Diamond(aim.X,aim.Y,7.f,Ivory,2.7f);
    }

    if(inbound)
    {
        const auto p=at(trial.target.order);
        const float r=trial.target.source==Source::Pass?unit*MarkRadius:17.f;
        circle(p,r,Ink,5.f,true);circle(p,r,Brass,2.6f,true);
        Diamond(p.X,p.Y,7.f,Brass,3.f);
    }

    Type(TEXT("SQUAD LEADER"),left,CY-374,17,Brass,Label);
    Type(TEXT("Air support"),left-2,CY-334,44,Ivory,Bold);
    const int stock=trial.AirLeft(team);
    if(trial.live)
    {
        for(int k=0;k<HouseTrial::AirLimit;++k)Rect(left+28*k,CY-258,23,8,k<stock?Ally:Bar);
        Type(FString::Printf(TEXT("%d / %d CALLS LEFT"),stock,HouseTrial::AirLimit),right,CY-265,17,Ally,Mono,1);
    }
    else Type(TEXT("UNLIMITED CALLS"),left,CY-265,17,Ally,Mono);
    Rect(left,CY-224,Chart::Width,1,Border);

    if(!ready)
    {
        const int sec=trial.WaitSeconds(team);
        const FString message=!stock?FString(TEXT("No calls left")):
            sec?FString::Printf(TEXT("Rearming   %d:%02d"),sec/60,sec%60):FString(TEXT("On hold"));
        Type(message,left,CY-163,31,Brass,Bold,0,Chart::Width);
        Type(!stock?TEXT("All aircraft used this round."):sec?TEXT("Both aircraft share this timer."):
            TEXT("Waiting for debris to settle."),left,CY-108,20,Silver,Regular,0,Chart::Width);
        if(inbound)
            Type(FString::Printf(TEXT("IMPACT IN %.1f s"),-lab.Clock),left,CY-36,20,Brass,Mono);
    }
    else for(int i=0;i<2;++i)
    {
        const bool selected=i?!bomb:bomb,over=Chart::Button(lab.Pointer)==i;
        const auto color=selected?Brass:over?Ivory:Fade;
        const float top=CY+Chart::Top+i*Chart::Step;
        Rect(left,top,Chart::Width,Chart::Height,selected?0x342c20:over?Wash:Ink);
        Edge(left,top,Chart::Width,Chart::Height,selected||over?color:Border);
        Rect(left+15,top+17,32,32,selected?Brass:Bar);
        Type(i?TEXT("5"):TEXT("7"),left+31,top+21,22,selected?Ink:Ivory,Mono,.5f);
        Type(i?TEXT("Stuka"):TEXT("Bombing run"),left+63,top+13,25,selected?Ivory:color,Bold);
        Type(i?TEXT("Single precision dive"):TEXT("Four bombs with spread"),left+63,top+50,18,selected?color:Silver,Regular);
        if(selected)
        {
            Stroke(right-37,top+35,right-30,top+42,Brass,3);
            Stroke(right-30,top+42,right-17,top+26,Brass,3);
        }
    }
    Type(ready||inbound?TEXT("TARGET"):TEXT("MAP POSITION"),left,CY+33,16,Soft,Label);
    FString address=TEXT("Choose a location");
    if(lab.Valid || inbound)
    {
        const auto q=inbound?trial.target.order.Flat():lab.Spot;
        const auto side=SideOf(q);
        const auto local=Orient(side,q);
        if(OnBuilding(side,q))
        {
            const auto row=RowAt(local.y);
            address=FString::Printf(TEXT("House %d  /  %s"),Number(side),
                row==Street?TEXT("Front"):row==Hall?TEXT("Hall"):TEXT("Rear"));
        }
        else if(local.y<Back)address=side==West17?TEXT("West yard"):TEXT("East yard");
        else if(FMath::Abs(q.y-3.42)<1.75)address=TEXT("Tram line");
        else address=q.x>19.?TEXT("North approach"):q.x< -19.?TEXT("South approach"):TEXT("Street");
        Type(FString::Printf(TEXT("%.0f m"),(q-me.pos.Flat()).Length()),right,CY+30,19,Silver,Mono,1);
    }
    Type(address,left,CY+66,28,Ivory,Bold,0,Chart::Width);
    if(ready)Type(near?TEXT("Danger close to your squad"):bomb?TEXT("Bombs may miss the circle."):
        TEXT("Roofs can intercept the dive."),left,CY+113,20,near?Foe:Silver,Regular,0,Chart::Width);
    Rect(left,CY+181,Chart::Width,1,Border);
    if(ready)
    {
        Type(TEXT("LMB"),left,CY+217,21,Brass,Mono);
        Type(TEXT("Click map to call"),right,CY+215,23,Ivory,Bold,1);
    }
    Type(TEXT("RMB / ESC"),left,CY+270,20,Silver,Mono);
    Type(ready?TEXT("Cancel"):TEXT("Close map"),right,CY+268,22,Silver,Regular,1);
    if(ready)Type(bomb?TEXT("4.5 M CIRCLE    /    6 S TO IMPACT"):TEXT("SINGLE DIVE    /    6 S TO IMPACT"),
        left,CY+356,16,Soft,Label,0,Chart::Width);
    else Type(trial.live?TEXT("ROUND IN PROGRESS"):TEXT("DAMAGE TEST"),left,CY+356,16,Soft,Label);
}
}
