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
    const bool barrage=IsBarrage(lab.MapAircraft);
    const bool heavy=lab.MapAircraft==Source::Artillery;
    const double spread=ScatterRadius(lab.MapAircraft);
    const bool leader=Class(G.Slot)==Leader;
    const bool ready=leader && (barrage?trial.BarrageReady(team):trial.AirReady(team));
    const HouseStrike* inbound=nullptr;
    const auto inFlight=[&](const HouseStrike& shot){
        return Team(shot.author)==team && shot.target.source!=Source::Charge && shot.elapsed<shot.target.LastImpact();
    };
    for(int i=0;i<trial.Active();++i)
    {
        const auto& shot=trial.StrikeAt(i);
        if(!ready && inFlight(shot) && IsBarrage(shot.target.source)==barrage)inbound=&shot;
    }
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
            if((!dashed || k%4) && a.X>=x && b.X>=x && a.X<=x+w && b.X<=x+w &&
                a.Y>=y && b.Y>=y && a.Y<=y+h && b.Y<=y+h)
                Stroke(a.X,a.Y,b.X,b.Y,color,thick);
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
    namespace car=Volga::Tram;
    const auto tram=at(car::Centre);
    for(int n=0;n<car::Bays;++n)
    {
        const auto here=at(car::At(car::Mid(n),0.,0.));
        const float length=float(car::Length(n)*unit),top=float(here.Y)-length*.5f;
        const float leftSide=float(here.X)-float(car::Width*unit);
        const float span=float(2.*car::Width*unit);
        const auto gone=[&](car::Panel p){return car::Gone(trial.tram,car::Part(n,p));};
        if(gone(car::Bed))
        {
            Rect(leftSide,top,span,length,0x293333,.91f);
            Stroke(leftSide+2,top+length-2,leftSide+span-2,top+2,Soft,1.6f,.77f);
            continue;
        }
        Rect(leftSide-1,top,span+2,length,Ink);
        Rect(leftSide+1,top+1,span-2,length-2,0x99644bu,gone(car::Lid)?.39f:1.f);
        if(!gone(car::Left))Rect(leftSide,top+1,2,length-2,Silver,.82f);
        if(!gone(car::Right))Rect(leftSide+span-2,top+1,2,length-2,Silver,.82f);
    }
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
        near|=lab.Valid && (lab.Spot-m.pos).FlatSq()<Volga::Square(barrage?spread+(heavy?4.7:3.5):bomb?9.75:7.15);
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
        const float radius=barrage?unit*spread:bomb?unit*MarkRadius:17.f;
        circle(aim,radius,Ink,5.6f,bomb||barrage);
        circle(aim,radius,color,2.8f,bomb||barrage);
        for(float dir:{-1.f,1.f})
        {
            const double tx=aim.X+dir*radius,ty=aim.Y+dir*radius;
            if(ty>=y+7 && ty<=y+h-7)Rect(aim.X-1.5f,ty-7,3,14,color);
            if(tx>=x+7 && tx<=x+w-7)Rect(tx-7,aim.Y-1.5f,14,3,color);
        }
        Diamond(aim.X,aim.Y,7.f,Ink,5.f);
        Diamond(aim.X,aim.Y,7.f,Ivory,2.7f);
    }

    for(int i=0;i<trial.Active();++i)
    {
        const auto& shot=trial.StrikeAt(i);
        if(!inFlight(shot))continue;
        const auto p=at(shot.target.order);
        const auto kind=shot.target.source;
        const float r=IsBarrage(kind)?unit*ScatterRadius(kind):kind==Source::Pass?unit*MarkRadius:17.f;
        circle(p,r,Ink,5.f,true);circle(p,r,Brass,2.6f,true);
        Diamond(p.X,p.Y,7.f,Brass,3.f);
    }

    Type(leader?TEXT("SQUAD LEADER"):TEXT("TWIN HOUSES"),left,CY-374,17,Brass,Label);
    Type(leader?TEXT("Fire support"):TEXT("Squad map"),left-2,CY-334,43,Ivory,Bold);
    if(trial.live)
    {
        SupportRow(left,CY-278,Chart::Width,false);
        SupportRow(left,CY-252,Chart::Width,true);
    }
    else Type(TEXT("UNLIMITED CALLS"),left,CY-265,17,Ally,Mono);
    Rect(left,CY-224,Chart::Width,1,Border);
    if(!leader)
    {
        Type(FString::Printf(TEXT("House %d"),Number(trial.house.goal)),left,CY-181,32,Ivory,Bold);
        Type(TEXT("Hold the building at the whistle."),left,CY-128,20,Silver,Regular,0,Chart::Width);
        Type(TEXT("Both floors and ruins count."),left,CY-94,20,Silver,Regular,0,Chart::Width);
        Type(TEXT("Your leader calls fire support."),left,CY-33,20,Brass,Regular,0,Chart::Width);
    }
    else for(int i=0;i<int(Chart::Options.size());++i)
    {
        const bool selected=lab.MapAircraft==Chart::Options[i];
        const bool over=Chart::Button(lab.Pointer)==i;
        const bool available=i>=2?trial.BarrageReady(team):trial.AirReady(team);
        const auto color=selected?Brass:over?Ivory:Fade;
        const float top=CY+Chart::Top+i*Chart::Step;
        const auto title=i==3?TEXT("Artillery"):i==2?TEXT("Mortars"):i==1?(team?TEXT("Dive bomber"):TEXT("Stuka")):TEXT("Bombing run");
        const auto* hint=i==3?TEXT("8 heavy shells   /   16 m"):i==2?TEXT("6 light shells   /   12 m"):
            i==1?TEXT("Single precision dive"):TEXT("Four bombs with spread");
        Rect(left,top,Chart::Width,Chart::Height,selected?0x342c20:over?Wash:Ink);
        Edge(left,top,Chart::Width,Chart::Height,selected||over?color:Border);
        Rect(left+15,top+19,32,32,selected?Brass:Bar);
        Type(i==3?TEXT("9"):i==2?TEXT("8"):i==1?TEXT("5"):TEXT("7"),left+31,top+23,22,selected?Ink:Ivory,Mono,.5f);
        Type(title,left+62,top+9,24,available?Ivory:Soft,Bold,0,Chart::Width-110);
        Type(hint,left+62,top+42,18,selected?color:Silver,Regular,0,Chart::Width-72);
        if(selected)
        {
            Stroke(right-37,top+32,right-30,top+39,Brass,3);
            Stroke(right-30,top+39,right-17,top+23,Brass,3);
        }
    }
    if(leader && trial.live)
        Type(TEXT("Air and guns rearm separately in 60 s"),left,CY+96,16,Silver,Regular,0,Chart::Width);
    Type(ready||inbound?TEXT("TARGET"):TEXT("MAP POSITION"),left,CY+121,16,Soft,Label);
    FString address=TEXT("Choose a location");
    if(lab.Valid || inbound)
    {
        const auto q=inbound?inbound->target.order.Flat():lab.Spot;
        const auto side=SideOf(q);
        const auto local=Orient(side,q);
        if(OnBuilding(side,q))
        {
            const auto row=RowAt(local.y);
            address=FString::Printf(TEXT("House %d  /  %s"),Number(side),
                row==Street?TEXT("Front"):row==Hall?TEXT("Hall"):TEXT("Rear"));
        }
        else if(local.y<Back)address=side==West17?TEXT("West yard"):TEXT("East yard");
        else if(FMath::Abs(car::Local(q).x)<=car::Half && FMath::Abs(car::Local(q).y)<=car::Width)
        {
            const int bay=car::Section(car::Local(q).x);
            address=car::Gone(trial.tram,car::Part(bay,car::Bed))?TEXT("Tram wreck"):
                car::Cab(bay)?TEXT("Tram 17  /  Cab"):TEXT("Tram 17  /  Seats");
        }
        else if(FMath::Abs(q.y-3.42)<1.75)address=TEXT("Tram line");
        else address=q.x>19.?TEXT("North approach"):q.x< -19.?TEXT("South approach"):TEXT("Street");
        Type(FString::Printf(TEXT("%.0f m"),(q-me.pos.Flat()).Length()),right,CY+119,19,Silver,Mono,1);
    }
    Type(address,left,CY+147,28,Ivory,Bold,0,Chart::Width);
    if(ready)Type(near?TEXT("Danger close to your squad"):barrage?TEXT("Random hits inside the circle."):
        bomb?TEXT("Bombs may miss the circle."):TEXT("Roofs can intercept the dive."),left,CY+192,20,near?Foe:Silver,Regular,0,Chart::Width);
    else if(inbound)
        Type(inbound->elapsed<0?FString::Printf(TEXT("IMPACT IN %.1f s"),-inbound->Seconds()):FString(TEXT("TAKE COVER")),
            left,CY+192,20,Brass,Mono);
    else if(leader)
    {
        const int wait=barrage?trial.BarrageSeconds(team):trial.WaitSeconds(team);
        const FString notice=wait?FString::Printf(TEXT("%s ready in %d:%02d"),barrage?TEXT("Guns"):TEXT("Aircraft"),wait/60,wait%60):
            FString(barrage?TEXT("No barrages left"):TEXT("No air calls left"));
        Type(notice,left,CY+192,20,Brass,Regular,0,Chart::Width);
    }
    Rect(left,CY+224,Chart::Width,1,Border);
    if(ready)
    {
        Type(TEXT("LMB"),left,CY+244,21,Brass,Mono);
        Type(TEXT("Click map to call"),right,CY+242,23,Ivory,Bold,1);
    }
    Type(TEXT("RMB / ESC"),left,CY+286,20,Silver,Mono);
    Type(ready?TEXT("Cancel"):TEXT("Close map"),right,CY+284,22,Silver,Regular,1);
    if(ready)Type(heavy?TEXT("16 M RADIUS   /   6 S TO IMPACT"):barrage?TEXT("12 M RADIUS   /   4 S TO IMPACT"):bomb?TEXT("4.5 M CIRCLE    /    6 S TO IMPACT"):TEXT("SINGLE DIVE    /    6 S TO IMPACT"),
        left,CY+356,16,Soft,Label,0,Chart::Width);
    else Type(trial.live?TEXT("ROUND IN PROGRESS"):TEXT("DAMAGE TEST"),left,CY+356,16,Soft,Label);
}
}
