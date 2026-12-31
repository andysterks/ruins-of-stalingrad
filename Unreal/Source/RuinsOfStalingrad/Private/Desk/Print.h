#pragma once
#include "Desk/DispatchGame.h"
#include "Engine/Canvas.h"

namespace Dispatch
{
namespace Paper
{
constexpr uint32 Ivory=0xfff3db,Brass=0xf4b359,Fade=0xb8c3c2,Soft=0x849596,
    Base=0x10191c,Ink=0x0a1114,Wash=0x253539,Border=0x44565a,Silver=0xd6ddda,
    Ally=0x83d6d4,Foe=0xf58368,Low=0xfb7255,Bar=0x334246,Leaf=0x97c279;
inline FLinearColor Hex(uint32 c,float a=1.f)
{
    auto v=FLinearColor::FromSRGBColor(FColor(uint8(c>>16),uint8(c>>8),uint8(c)));
    v.A=a;return v;
}
enum EFace { Regular, Bold, Mono, Caps, Label };
}
class FPrint
{
public:
    FPrint(FGame& Play,ARuinsOverlay& Hud,UCanvas& Screen,UFont* Large,UFont* Small,APlayerController& PC);
    void Render();
private:
    FGame& G;
    ARuinsOverlay& Hud;
    UCanvas& Canvas;
    UFont *Title,*Fixed;
    APlayerController& Controller;
    float Scale,W,H,X,Y,CX,CY,MX=-350,MY=-320;
    bool Down=false;
    void Rect(float x,float y,float w,float h,uint32 ink,float alpha=1.f);
    void Stroke(float x,float y,float u,float v,uint32 ink,float thick=1.f,float alpha=1.f);
    void Edge(float x,float y,float w,float h,uint32 ink,float alpha=1.f);
    void FadeRect(float x,float y,float w,float h,uint32 ink,float a,float b,bool vertical=false);
    void Type(const FString& s,float x,float y,float height,uint32 ink,Paper::EFace face=Paper::Regular,float align=0.f,
        float limit=0.f,float opacity=1.f,bool shaded=false);
    bool Over(float x,float y,float w,float h) const;
    bool Press(float x,float y,float w,float h,EAction action,int arg=0);
    void Button(float x,float y,float w,float h,const FString& title,EAction action,bool hot=false,int arg=0,bool disabled=false);
    void Envelope(float x,float y,float size,uint32 ink,float alpha=1.f);
    void Diamond(float x,float y,float radius,uint32 ink,float weight=2.f,float alpha=1.f);
    void Cross(float x,float y,float size,uint32 ink);
    void Bars(float x,float y,uint32 ink,bool open,float power=1.f);
    void Logotype(float x,float y,float size);
    void Emblem(float x,float y,int role,uint32 ink);
    void Front();
    void Intro(const FString& title,const FString& eyebrow,const FString& sub);
    void Brush(bool wide);
    void Unit();
    void Dial();
    void Preferences();
    void Instructions(bool playing);
    void Pause(bool exit);
    void MatchHud();
    void Casualty();
    void House();
    void SupportRow(float left,float y,float width,bool battery,float alpha=1.f);
    void SupportReport(float right,float y);
    void StrikeMap();
    void Combat();
    void Reticle();
    void Tracker();
    void Roster(bool end);
    void Squads(float Left,float Top,float Width,bool Deliveries);
    void Map();
    void Voice();
    void Notice();
    void Stats();
    void Card(float x,float y,float w,float h,const FString& title);
    bool Project(Volga::Vec at,FVector2D& point);
    void Destination(Volga::Vec at,const FString& title,uint32 color,int glyph,bool clamp=true,float opacity=1.f);
};
}
