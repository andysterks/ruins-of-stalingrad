#include "RuinsMode.h"
#include "Art/Works.h"
#include "Combat/Range.h"
#include "Desk/DispatchGame.h"
#include "MovementStudy.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UObject/ConstructorHelpers.h"

ARuinsOverlay::ARuinsOverlay()
{
    static ConstructorHelpers::FObjectFinder<UFont> body(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    static ConstructorHelpers::FObjectFinder<UFont> mono(TEXT("/Engine/EngineFonts/DroidSansMono.DroidSansMono"));
    DisplayFont=body.Object;
    MonoFont=mono.Object;
}
namespace
{
struct FSiteLabel final : FCanvasTextItem
{
    using FCanvasTextItem::FCanvasTextItem;
    using FCanvasTextItem::GetTextSize;
};
FLinearColor Ink(uint32 c,float alpha=1.f)
{
    auto out=FLinearColor::FromSRGBColor(FColor(uint8(c>>16),uint8(c>>8),uint8(c)));
    out.A=alpha;
    return out;
}
}
void ARuinsOverlay::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !PlayerOwner) return;
    auto* p=Cast<ARuinsWalker>(PlayerOwner->GetPawn());
    if(p && p->Game && !p->Game->OnRange())
    {
        p->Game->Draw(*this,Canvas,DisplayFont,MonoFont,PlayerOwner);
        return;
    }
    if(!p || (p->bClean && !p->bMap && !p->bMenu)) return;
    const float w=float(Canvas->SizeX),h=float(Canvas->SizeY),scale=FMath::Min(h/900.f,w/1350.f);
    const float sw=w/scale,sh=h/scale;
    const auto cream=Ink(0xffefd6), sand=Ink(0xffc263), faint=Ink(0xb9c1bc), dark=Ink(0x122027,.966f);
    const auto line=[&](float x,float y,float a,float b,FLinearColor tint,float size=1.f) {
        DrawLine(x*scale,y*scale,a*scale,b*scale,tint,size*scale);
    };
    const auto box=[&](float x,float y,float a,float b,FLinearColor tint) { DrawRect(tint,x*scale,y*scale,a*scale,b*scale); };
    const auto label=[&](const FString& s,float x,float y,float size,FLinearColor tint,bool mono=false,float center=0.f) {
        auto* font=mono?MonoFont.Get():DisplayFont.Get();
        if(!font) font=GEngine->GetMediumFont();
        // Rasterise at the final display size, even on a high-DPI desktop.
        auto format=font->GetLegacySlateFontInfo();
        format.Size=FMath::Max(8.f,FMath::RoundToFloat(size*scale*.635f));
        if(!mono && size>32.f) format.TypefaceFontName=TEXT("Bold");
        FSiteLabel item(FVector2D::ZeroVector,FText::FromString(s),format,tint);
        const FVector2D dims=item.GetTextSize(1.f);
        item.Position=FVector2D(FMath::RoundToDouble(x*scale-center*dims.X),
            FMath::RoundToDouble(y*scale+(size*scale-dims.Y)*.5));
        Canvas->DrawItem(item);
    };
    float mx=-100.f,my=-100.f;
    if(PlayerOwner->GetMousePosition(mx,my)) {mx/=scale;my/=scale;}
    const auto over=[&](float x,float y,float a,float b){return mx>=x && mx<=x+a && my>=y && my<=y+b;};
    const bool pressed=PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const FString zone=UTF8_TO_TCHAR(p->LocationName());
    if(p->bShowFPS && !p->bMap && !p->bMenu)
    {
        box(sw-191,28,159,37,Ink(0x101d22,.84f));
        label(FString::Printf(TEXT("%03d FPS  %.1fms"),FMath::RoundToInt(1000.f/FMath::Max(p->FrameMs,.1f)),p->FrameMs),
            sw-178,36,20,sand,true);
    }
    if(!p->bMenu&&!p->bMap)
    {
        if(p->Range)
        {
            const auto& range=*p->Range;
            const auto& kit=range.Kit;
            const auto project=[&](FVector point,FVector2D& uv)
            {
                if(!PlayerOwner->ProjectWorldLocationToScreen(point,uv,true)) return false;
                uv/=scale;
                return uv.X>0.&&uv.Y>0.&&uv.X<sw&&uv.Y<sh;
            };
            FVector2D at(sw*.5f,sh*.5f);
            bool aim=!p->bJog&&p->bDisplayRifle&&!kit.Reloading;
            if(p->bThirdPerson) aim=aim&&project(range.Sight,at);
            if(aim && (p->Zoom<.80f||p->bThirdPerson))
            {
                box(float(at.X)-2.2f,float(at.Y)-2.2f,4.4f,4.4f,Ink(0x101415,.72f));
                box(float(at.X)-1.3f,float(at.Y)-1.3f,2.6f,2.6f,cream);
            }
            for(int i=0;i<range.Arc.Num();++i)
            {
                if(!project(range.Arc[i],at)) continue;
                const double v=i+1==range.Arc.Num()?4.:1.85;
                box(at.X-v-1,at.Y-v-1,v*2+2,v*2+2,Ink(0x1f1615,.56f));
                box(at.X-v,at.Y-v,v*2,v*2,sand);
            }
            const float right=sw-35.f;
            const float base=sh-103.f;
            box(right-249,base,249,70,Ink(0x101b21,.81f));
            const FString item=kit.Grenade?TEXT("F-1  /  GRENADE"):TEXT("MOSIN  /  91-30");
            label(item,right-231,base+10,18,cream,true);
            if(kit.Grenade)
                label(kit.Prepared?TEXT("RELEASE TO THROW"):!kit.Ready()?TEXT("DRAWING"):TEXT("G   RIFLE"),right-230,base+37,19,sand,true);
            else
            {
                for(int i=0;i<kit.Capacity;++i)
                    box(right-230+i*10,base+38,6,16,i<kit.Rounds?sand:Ink(0x4e5a5e));
                label(kit.Reloading?TEXT("RELOADING"):kit.Rounds?TEXT("G  GRENADE"):TEXT("R  RELOAD"),
                    right-18,base+36,18,cream,true,1.f);
            }
            if(kit.Reloading) box(right-249,base+68,249*float(kit.Load/kit.LoadTime),2,sand);
            if(range.Toast>0.)
            {
                box(sw*.5f-195,sh-157,390,39,Ink(0x101b21,.84f));
                label(range.Notice,sw*.5f,sh-148,20,cream,true,.5f);
            }
            if(p->bShowFPS)
            {
                box(right-304,80,304,range.ReportTime>0.?70:39,Ink(0x101b21,.88f));
                label(FString::Printf(TEXT("RANGE  /  %02d STANDING"),range.Company.Remaining()),right-289,90,18,cream,true);
                if(range.ReportTime>0.) label(range.Result,right-289,119,18,sand,true);
            }
        }
        if (p->Intro>.0f)
        {
            const float a=FMath::Min(1.f,p->Intro*1.9f);
            const float x=37.f,y=sh-164.f;
            box(x,y,591,123,Ink(0x101b21,.877f*a));
            box(x,y,4,123,Ink(0xf9b757,a));
            label(TEXT("OCTOBER 1942    /    MACHINE WORKS"),x+23,y+12,18,Ink(0xffbe63,a),true);
            label(TEXT("Ruins of Stalingrad"),x+22,y+31,45,Ink(0xfff0d5,a));
            label(TEXT("LMB  Fire    RMB  Aim    F5  Reset    F6  Shuffle    ESC  Keys"),x+23,y+86,17,Ink(0xcbd3cc,a),true);
        }
        else if(p->InspectionHint>0.f)
        {
            const float a=FMath::Min(1.f,p->InspectionHint*2.f);
            box(36,sh-114,623,78,Ink(0x101b21,.88f*a));
            box(36,sh-114,4,78,Ink(0xffbe63,a));
            label(TEXT("THIRD PERSON    /    T  RETURN TO FIRST PERSON"),55,sh-102,18,Ink(0xffbe63,a),true);
            label(TEXT("ALT + Mouse  Orbit     Wheel  Zoom     Middle click  Reset"),55,sh-73,19,Ink(0xffefd6,a),true);
        }
        else if(p->AreaNotice>.0f)
        {
            const float a=FMath::Min(1.f,p->AreaNotice*2.f);
            box(36,sh-83,259,45,Ink(0x101c21,.82f*a));
            box(36,sh-83,4,45,Ink(0xf3af4b,a));
            label(zone.ToUpper(),53,sh-72,21,Ink(0xffedcd,a),true);
        }
        return;
    }
    box(0,0,sw,sh,Ink(0x070f16,.54f));
    const float x=sw*.5f-567,y=sh*.5f-356;
    box(x,y,1134,712,dark);
    box(x,y,1134,4,sand);
    const bool back=over(x+929,y+23,170,54);
    box(x+929,y+23,170,54,back?sand:Ink(0x27383d));
    label(TEXT("ESC   RESUME"),x+1014,y+39,21,back?dark:cream,true,.5f);
    label(TEXT("RUINS OF STALINGRAD     /     OCTOBER 1942"),x+39,y+23,18,sand,true);
    label(p->bMap?TEXT("Machine Works"):TEXT("Firing range"),x+37,y+46,43,cream);
    line(x+39,y+103,x+1096,y+103,Ink(0x536166));
    if(back&&pressed) {p->bMap=false;p->SetMenu(false);return;}
    if(p->bMap)
    {
        const float cx=x+417.f,cy=y+289.f,u=10.38f;
        const auto paper=Ink(0xd2b893),rail=Ink(0x685c4e), stone=Ink(0x776048), blue=Ink(0x2d6472);
        const auto pos=[&](double a,double b){return FVector2f(cx+float(b)*u,cy-float(a)*u);};
        const auto wall=[&](double a,double b,double c,double d,FLinearColor col,float width)
        {
            const auto v=pos(a,b),q=pos(c,d);
            line(v.X,v.Y,q.X,q.Y,col,width);
        };
        const auto tile=[&](double a,double b,double c,double d,FLinearColor col)
        {
            const auto v=pos(a,b),q=pos(c,d);
            box(v.X,v.Y,q.X-v.X,q.Y-v.Y,col);
        };
        box(x+38,y+130,757,494,paper);
        tile(10.5,-34.,-8.,34.,Ink(0xe5d3b3));
        tile(10.5,-18.,7.,18.,Ink(0xb6b497));
        tile(3.3,-33.1,-2.2,-24.5,Ink(0xc4a882));
        tile(-16.5,-17.5,-20.5,17.5,Ink(0x999678));
        for(int i=-4;i<=2;i++)
            wall(5.*i,-34.,5.*i,34.,Ink(0xb9a380),1.f);
        for(int i=-6;i<=6;i++)
            wall(-23.,5.*i,10.5,5.*i,Ink(0xb9a380),1.f);
        for(float j=-34.f;j<34.f;j+=1.4f) wall(-14.06,j,-11.56,j,rail,1.49f);
        for(float f:{-12.04f,-13.63f}) wall(f,-34.,f,34.,rail,1.7f);
        wall(-12.84,5.87,-12.84,16.,stone,28.f);
        wall(-12.84,-26.60,-12.84,-18.31,stone,28.f);
        wall(10.5,-34.,10.5,34.,stone,5.f);
        wall(-23.,-34.,-23.,34.,stone,5.f);
        for(int s:{-1,1})
        {
            wall(-23.,34.*s,10.5,34.*s,stone,5.f);
            wall(-8.,22.*s,-5.4,22.*s,stone,4.f);
            wall(-2.,22.*s,4.28,22.*s,stone,4.f);
            wall(7.66,22.*s,10.5,22.*s,stone,4.f);
            wall(-8.,s*5.3,-8.,12.8*s,stone,5.f);
            wall(-8.,s*16.6,-8.,s*26.18,stone,5.f);
            wall(-8.,s*29.82,-8.,s*34.,stone,5.f);
            wall(-3.6,s*5.1,-3.6,s*8.8,blue,11.f);
            wall(3.53,7.8*s,4.68,7.8*s,blue,10.f);
            wall(2.27,28.+s*2.866,2.275,28.+s*2.866,blue,28.f);
            tile(7.,15.6*s-1.18,-.26,15.6*s+1.18,Ink(0xb6b497));
            for(int k=0;k<11;++k)
            {
                wall(.66*k,15.6*s-1.15,.66*k,15.6*s+1.15,rail,1.2f);
                wall(-16.5,s*(10.5+.67*k),-20.5,s*(10.5+.67*k),rail,1.2f);
            }
            for(double px:{4.83,-6.58}) tile(px+.5,s*4.3-.5,px-.5,s*4.3+.5,stone);
        }
        label(TEXT("N"),x+752,y+140,19,rail,true,.5f);
        line(x+752,y+160,x+752,y+176,rail,2.f);
        line(x+752,y+160,x+747,y+167,rail,2.f);
        line(x+752,y+160,x+757,y+167,rail,2.f);
        label(TEXT("GANTRY"),cx,y+191,17,rail,true,.5f);
        label(TEXT("CELLAR"),cx,y+471,16,Ink(0x36372d),true,.5f);
        label(TEXT("RAIL YARD"),cx+218,y+433,16,rail,true,.5f);
        box(x+58,y+579,10*u,4,stone);
        box(x+58,y+576,2,10,stone);
        box(x+58+10*u,y+576,2,10,stone);
        label(TEXT("10 m"),x+58,y+591,16,rail,true);
        label(TEXT("JUMP TO"),x+824,y+134,20,sand,true);
        int32 action=-1;
        const auto at=pos(p->Feet().X*.01,p->Feet().Y*.01);
        bool onPin=false;
        for(int i=0;i<int(UE_ARRAY_COUNT(Volga::Stops));++i)
        {
            const auto& stop=Volga::Stops[i];
            const auto pin=pos(stop.feet.x,stop.feet.y);
            onPin=onPin || (pin-at).Size()<17.f;
            const float py=y+172+56*i;
            const bool hit=over(x+822,py,278,47) || over(pin.X-16,pin.Y-16,32,32);
            const bool here=zone.Equals(UTF8_TO_TCHAR(stop.name));
            const auto number=FString::FromInt(i+1);
            box(pin.X-13,pin.Y-13,26,26,hit?sand:Ink(0x23383c));
            label(number,pin.X,pin.Y-10,20,hit?dark:cream,true,.5f);
            box(x+822,py,276,47,hit?sand:here?Ink(0x384c50):Ink(0x22333b));
            label(number,x+836,py+12,23,hit?dark:sand,true);
            label(UTF8_TO_TCHAR(stop.name),x+868,py+10,25,hit?dark:cream);
            if(hit&&pressed) action=i;
        }
        const float yaw=FMath::DegreesToRadians(float(p->GetControlRotation().Yaw));
        const FVector2f dir(FMath::Sin(yaw),-FMath::Cos(yaw)),r(-dir.Y,dir.X);
        auto q=at+dir*27.f;
        for(float s:{-1.f,1.f})
        {
            const auto corner=at+dir*14.f+r*(s*8.f);
            line(q.X,q.Y,corner.X,corner.Y,Ink(0xffefd2),6.f);
            line(q.X,q.Y,corner.X,corner.Y,Ink(0xc53e23),3.8f);
        }
        if(!onPin)
            box(at.X-3.7f,at.Y-3.7f,7.4f,7.4f,Ink(0xf84c22));
        label(TEXT("YOU"),x+823,y+588,20,Ink(0xff855b),true);
        label(zone,x+878,y+585,25,cream);
        label(TEXT("Select a location on the plan or use 1 - 7 while exploring."),x+38,y+650,24,faint);
        if(action>=0) p->Place(action);
        return;
    }
    const TCHAR* entries[][2]={
        {TEXT("W A S D"),TEXT("Move")},{TEXT("MOUSE"),TEXT("Look around")},
        {TEXT("SHIFT / SPACE"),TEXT("Sprint  /  Jump or rise")},{TEXT("C  /  CTRL"),TEXT("Toggle crouch  /  Hold crouch")},
        {TEXT("Z"),TEXT("Go prone or stand")},{TEXT("Q  /  E"),TEXT("Lean left or right")},
        {TEXT("MOUSE 1 / 2"),TEXT("Fire / Aim   or   Throw / Toss")},
        {TEXT("R   /   G"),TEXT("Reload  /  Switch to grenades")},
        {TEXT("F5   /   F6"),TEXT("Reset targets  /  New positions")},
        {TEXT("V"),TEXT("Lower or raise rifle")},{TEXT("P"),TEXT("Show or hide uniform studies")},
        {TEXT("T"),TEXT("First or third person")},{TEXT("ALT + MOUSE"),TEXT("Orbit while moving")},
        {TEXT("WHEEL"),TEXT("Zoom in third person")},{TEXT("MIDDLE MOUSE"),TEXT("Reset third-person view")},
        {TEXT("M  /  TAB"),TEXT("Site map")},{TEXT("1 - 7"),TEXT("Jump to a location")},
        {TEXT("H"),TEXT("Hide overlays")},{TEXT("F3"),TEXT("Frame time and FPS")},
        {TEXT("-  /  +"),TEXT("Mouse sensitivity")}
    };
    for(int i=0;i<int(UE_ARRAY_COUNT(entries));++i)
    {
        const float col=x+39+(i/10)*545, at=y+124+(i%10)*40;
        label(entries[i][0],col,at+2,20,sand,true);
        label(entries[i][1],col+151,at,24,cream);
        line(col,at+34,col+515,at+34,Ink(0x324247));
    }
    label(TEXT("Hold a mouse button to preview a throw. Release to start the fuse."),x+38,y+538,22,faint);
    label(FString::Printf(TEXT("MOUSE  %.3f"),p->Sensitivity),x+1095,y+540,20,faint,true,1.f);
    for(int i=0;i<3;++i)
    {
        const float left=x+39+i*360;
        const bool hover=over(left,y+594,337,64);
        const bool light=hover || i==0;
        box(left,y+594,337,64,light?(hover?cream:sand):Ink(0x2c4048));
        label(i==0?TEXT("Resume"):i==1?TEXT("Site map  [M]"):TEXT("Main menu  [Q]"),
            left+168,y+612,26,light?dark:cream,false,.5f);
        if (pressed&&hover)
        {
            if(i==2 && p->Game) p->Game->Click={Dispatch::EAction::Return,0};
            else if(i==2) UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            else { p->bMap=i==1; p->SetMenu(false); }
            return;
        }
    }
    label(TEXT("LOCAL BUILD    /    0.5.1"),x+39,y+674,15,faint,true);
}
