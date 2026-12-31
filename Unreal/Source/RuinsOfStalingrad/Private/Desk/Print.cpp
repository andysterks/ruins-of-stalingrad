#include "Desk/Print.h"
#include "Desk/HouseSite.h"
#include "Desk/StrikeChart.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"

namespace Dispatch
{
using namespace Paper;
namespace
{
struct FLineText final : FCanvasTextItem
{
    using FCanvasTextItem::FCanvasTextItem;
    using FCanvasTextItem::GetTextSize;
};
}
FPrint::FPrint(FGame& game,ARuinsOverlay& hud,UCanvas& screen,UFont* title,UFont* fixed,APlayerController& pc)
    :G(game),Hud(hud),Canvas(screen),Title(title),Fixed(fixed),Controller(pc)
{
    Scale=ScreenScale(Canvas.SizeX,Canvas.SizeY);
    W=Canvas.SizeX/Scale;H=Canvas.SizeY/Scale;
    X=FMath::Max(0.f,(W-1750.f)*.5f);Y=(H-900.f)*.5f;
    CX=W*.5f;CY=H*.5f;
    if(pc.GetMousePosition(MX,MY)){MX/=Scale;MY/=Scale;}
    Down=pc.WasInputKeyJustPressed(EKeys::LeftMouseButton)&&G.Click.Action==EAction::None;
}
void FPrint::Rect(float x,float y,float w,float h,uint32 ink,float alpha)
{
    if(w<=0.||h<=0.||alpha<=0.)return;
    Hud.DrawRect(Hex(ink,alpha),x*Scale,y*Scale,FMath::Max(1.f,w*Scale),FMath::Max(1.f,h*Scale));
}
void FPrint::Stroke(float x,float y,float u,float v,uint32 ink,float thick,float alpha)
{
    if(alpha<=.0001f)return;
    if(alpha>=.999f)
    {
        Hud.DrawLine(x*Scale,y*Scale,u*Scale,v*Scale,Hex(ink),FMath::Max(1.f,thick*Scale));
        return;
    }
    const auto across=FVector2D(y-v,u-x).GetSafeNormal()*(.5f*FMath::Max(1.f,thick*Scale));
    const auto a0=FVector2D(x*Scale,y*Scale),a1=FVector2D(u*Scale,v*Scale);
    FCanvasUVTri a,b;
    a.V0_Pos=a0-across;a.V1_Pos=a1-across;a.V2_Pos=a1+across;
    b.V0_Pos=a0-across;b.V1_Pos=a1+across;b.V2_Pos=a0+across;
    a.V0_Color=a.V1_Color=a.V2_Color=b.V0_Color=b.V1_Color=b.V2_Color=Hex(ink,alpha);
    FCanvasTriangleItem item(a,GWhiteTexture);
    item.TriangleList.Add(b);
    item.BlendMode=SE_BLEND_Translucent;
    Canvas.DrawItem(item);
}
void FPrint::Edge(float x,float y,float w,float h,uint32 ink,float alpha)
{
    Rect(x,y,w,1,ink,alpha);Rect(x,y+h-1,w,1,ink,alpha);
    Rect(x,y,1,h,ink,alpha);Rect(x+w-1,y,1,h,ink,alpha);
}
void FPrint::FadeRect(float x,float y,float w,float h,uint32 ink,float a,float b,bool vertical)
{
    const FVector2D p0(x*Scale,y*Scale),p1((x+w)*Scale,y*Scale),p2((x+w)*Scale,(y+h)*Scale),p3(x*Scale,(y+h)*Scale);
    const auto start=Hex(ink,a),end=Hex(ink,b);
    FCanvasUVTri first,second;
    first.V0_Pos=p0;first.V1_Pos=p1;first.V2_Pos=p2;
    first.V0_Color=start;first.V1_Color=vertical?start:end;first.V2_Color=end;
    second.V0_Pos=p0;second.V1_Pos=p2;second.V2_Pos=p3;
    second.V0_Color=start;second.V1_Color=end;second.V2_Color=vertical?end:start;
    FCanvasTriangleItem tile(first,GWhiteTexture);
    tile.TriangleList.Add(second);
    tile.BlendMode=SE_BLEND_Translucent;
    Canvas.DrawItem(tile);
}
void FPrint::Type(const FString& s,float x,float y,float size,uint32 ink,Paper::EFace face,float align,float limit,float opacity,bool shaded)
{
    if(s.IsEmpty()||opacity<.001f)return;
    auto* font=face==Mono||face==Label?Fixed:Title;
    if(!font)font=GEngine->GetMediumFont();
    auto format=font->GetLegacySlateFontInfo();
    format.Size=FMath::Max(7.f,FMath::RoundToFloat(size*Scale*.663f));
    if(face==Bold||face==Caps)format.TypefaceFontName=TEXT("Bold");
    format.LetterSpacing=face==Caps?70:face==Label?119:0;
    FLineText item(FVector2D::ZeroVector,FText::FromString(s),format,Hex(ink,opacity));
    auto dims=item.GetTextSize(1.f);
    if(limit>0.f && dims.X>limit*Scale)
    {
        item.Scale=FVector2D(limit*Scale/dims.X);
        dims*=item.Scale.X;
    }
    if(shaded)item.EnableShadow(Hex(0x050809,opacity*.94f),FVector2D(1.22f*Scale,1.23f*Scale));
    item.Position={FMath::RoundToDouble(x*Scale-align*dims.X),FMath::RoundToDouble(y*Scale+(size*Scale-dims.Y)*.5)};
    Canvas.DrawItem(item);
}
bool FPrint::Over(float x,float y,float w,float h) const
{
    return MX>=x && MX<x+w && MY>=y && MY<y+h;
}
bool FPrint::Press(float x,float y,float w,float h,EAction action,int value)
{
    if(!Over(x,y,w,h))return false;
    if(Down)
    {
        G.Click={action,value};
        Down=false;
    }
    return true;
}
void FPrint::Button(float x,float y,float w,float h,const FString& title,EAction action,bool hot,int arg,bool disabled)
{
    const bool focus=!disabled&&Press(x,y,w,h,action,arg);
    const bool active=hot&&!disabled;
    Rect(x,y,w,h,disabled?Base:active?focus?Ivory:Brass:focus?Bar:Wash,disabled?.64f:.979f);
    if(!active)Edge(x,y,w,h,focus?Ivory:Border);
    Type(title,x+w*.5f,y+(h-21)*.5f,21,disabled?Soft:active?Ink:Ivory,Bold,.5f,w-22);
}
void FPrint::Envelope(float x,float y,float r,uint32 ink,float alpha)
{
    float l=x-r,t=y-r*.647f,w=2*r,h=1.294f*r,s=FMath::Max(1.6f,r*.115f);
    Stroke(l,t,l+w,t,ink,s,alpha);Stroke(l,t,l,t+h,ink,s,alpha);
    Stroke(l+w,t,l+w,t+h,ink,s,alpha);Stroke(l,t+h,l+w,t+h,ink,s,alpha);
    Stroke(l,t,x,y+.16f*r,ink,s,alpha);Stroke(x,y+.16f*r,l+w,t,ink,s,alpha);
    Stroke(l,t+h,x-.33f*r,y-.04f*r,ink,s,alpha);Stroke(l+w,t+h,x+.33f*r,y-.04f*r,ink,s,alpha);
}
void FPrint::Diamond(float x,float y,float r,uint32 ink,float thick,float alpha)
{
    for(int u:{-1,1}) for(int v:{-1,1}) Stroke(x+r*u,y,x,y+r*v,ink,thick,alpha);
}
void FPrint::Cross(float x,float y,float size,uint32 ink)
{
    Rect(x-size,y-size*.31f,size*2,size*.62f,ink);Rect(x-size*.31f,y-size,size*.62f,size*2,ink);
}
void FPrint::Bars(float x,float y,uint32 ink,bool open,float power)
{
    for(int j=-2;j<=2;++j)
    {
        const float h=open?(9.f-FMath::Abs(j)*2.34f)*power:2.f;
        Rect(x+j*4.f,y-h,2.5f,2*h,ink);
    }
}
void FPrint::Emblem(float x,float y,int role,uint32 ink)
{
    if(role==0)for(int sign:{-1,1})for(float n:{-4.f,3.f})Stroke(x,y+n-3.f,x+12*sign,y+n+4.f,ink,3.f);
    if(role==1){Diamond(x,y,11,ink,2.4f);Rect(x-2,y-2,4,4,ink);}
    if(role==2) for(int j=-1;j<=1;++j)
    {
        Rect(x+6*j-1.8f,y-6,3.6f,13.f,ink);
        Rect(x+6*j-1.25f,y-9.3f,2.5f,4.f,ink);
        Rect(x+6*j-2.f,y+8,4.f,2.3f,ink);
    }
}
void FPrint::Render()
{
    if(G.Owner.Site->House && !G.Online)
    {
        if(G.Stage && G.Picture && G.Picture->started)
        {
            if(G.Owner.Site->House->Area)StrikeMap();
            else if(!G.Clean || G.Roster)House();
        }
        return;
    }
    const bool play=G.Stage.IsValid();
#if WITH_EDITOR
    if(!play && G.Survey && G.Clean)return;
#endif
    if(play && G.Picture && G.Picture->started && G.Page==EPage::Playing) MatchHud();
    else if(!play) Brush(G.Page!=EPage::Front);
    switch(G.Page)
    {
    case EPage::Front:Front();break;
    case EPage::Solo:case EPage::Host:case EPage::Room:Unit();break;
    case EPage::Tag:case EPage::Join:case EPage::Wait:Dial();break;
    case EPage::Options:Preferences();break;
    case EPage::Orders:Instructions(false);break;
    case EPage::Break:case EPage::Exit:Pause(G.Page==EPage::Exit);break;
    case EPage::Finished:Roster(true);break;
    case EPage::Playing:
        if(!G.Picture || !G.Picture->started)
        {
            Rect(0,0,W,H,Ink);
            Type(TEXT("Joining the squad"),CX,CY-21,42,Ivory,Bold,.5);
        }
        break;
    default:break;
    }
    if(G.Clean && G.Page==EPage::Playing)return;
    if(G.Online&&G.Online->Ready())Voice();
    Notice();
    if(G.Preferences.Stats)Stats();
}
void FGame::Draw(ARuinsOverlay& hud,UCanvas* screen,UFont* title,UFont* mono,APlayerController* controller)
{
    if(!screen||!controller)return;
    FPrint(*this,hud,*screen,title,mono,*controller).Render();
}
}
