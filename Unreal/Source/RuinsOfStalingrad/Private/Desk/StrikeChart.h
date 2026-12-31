#pragma once
#include "Play/Breakage.h"

namespace Dispatch
{
// The cursor and the drawing use the same centred, aspect-preserving
// canvas. North is +X, east is +Y, as on the Dispatch district maps.
inline float ScreenScale(int width,int height)
{
    return FMath::Max(.1f,FMath::Min(height/900.f,width/1440.f));
}

struct FStrikeChart
{
    static constexpr float Meter=11.f,Mid=-191.f;
    static constexpr float Left=334.f,Width=327.f,Top=-206.f,Step=76.f,Height=69.f;
    using Source=Volga::Breakage::Source;
    static constexpr std::array<Source,4> Options{Source::Pass,Source::Dive,Source::Mortars,Source::Artillery};

    static FVector2D Cursor(int w,int h,float x,float y)
    {
        return FVector2D(x-.5f*w,y-.5f*h)/ScreenScale(w,h);
    }
    static FVector2D At(Volga::Vec p){return {Mid+p.y*Meter,-p.x*Meter};}
    static bool Read(FVector2D cursor,Volga::Vec& spot)
    {
        const auto& d=Volga::Block(Volga::Tenements,true);
        const Volga::Vec p{-cursor.Y/Meter,(cursor.X-Mid)/Meter,0.};
        if(!(p.x>=d.west && p.x<=d.east && std::abs(p.y)<=d.depth))return false;
        spot=p;
        return true;
    }
    static int Button(FVector2D cursor)
    {
        if(cursor.X>=Left && cursor.X<Left+Width)
            for(int i=0;i<int(Options.size());++i)
                if(cursor.Y>=Top+Step*i && cursor.Y<Top+Step*i+Height)return i;
        return -1;
    }
};
}
