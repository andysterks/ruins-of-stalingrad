#pragma once
#include "Meters.h"

// The only live carriage in Twin Houses. Both houses can be struck in
// different orders, but the tram always belongs to the street between them.
namespace Volga::Tram
{
inline constexpr Vec Centre{5.66,3.42,0.};
constexpr double Angle=.026,Half=5.21,Width=1.227,Saloon=3.8,DeckHeight=.889;
constexpr int Bays=5;
constexpr std::array<double,Bays+1> Edges{-Half,-Saloon,-Saloon/3.,Saloon/3.,Saloon,Half};
enum Panel { Bed,Left,Right,Lid };
constexpr bool Cab(int bay){return bay==0 || bay==Bays-1;}
constexpr double Mid(int bay){return (Edges[bay]+Edges[bay+1])*.5;}
constexpr double Length(int bay){return Edges[bay+1]-Edges[bay];}
constexpr int Part(int bay,Panel p){return bay*4+int(p);}
constexpr int Nose(int bay){return 4*Bays+(bay?2:0);}
constexpr int Screen(int bay){return Nose(bay)+1;}
constexpr int Count=4*Bays+4;
constexpr int Bay(int panel){return panel<4*Bays?panel/4:panel<Nose(Bays-1)?0:Bays-1;}
constexpr int Section(double x)
{
    for(int i=1;i<Bays;++i)if(x<Edges[i])return i-1;
    return Bays-1;
}
inline Vec Local(Vec p)
{
    const auto d=Direction(Angle);
    const auto off=p-Centre;
    return {d.Dot(off),d.Right().Dot(off),off.z};
}
inline Vec At(double x,double y,double z)
{
    const auto d=Direction(Angle);
    return Centre+d*x+d.Right()*y+Vec{0.,0.,z};
}
inline Vec Pivot(int id)
{
    const int n=Bay(id);
    if(id>=4*Bays)return At(n?Half:-Half,0.,id==Nose(n)?1.27:2.53);
    const bool side=id==Part(n,Left)||id==Part(n,Right);
    return At(Mid(n),side?(id%4==Left?-1.:1.)*(Cab(n)?1.69:Width):0.,
        side?(Cab(n)?.43:1.85):id==Part(n,Lid)?3.3:.52);
}
using Mask=uint32_t;
static_assert(Count<32);
constexpr Mask Bit(int id){return 1u<<id;}
constexpr Mask All=Bit(Count)-1;
constexpr bool Gone(Mask m,int id){return (m&Bit(id))!=0;}
struct Damage
{
    Mask before=0,added=0;
    std::array<int,Count> tick{};
    Mask At(int time) const
    {
        Mask out=before;
        for(int i=0;i<Count;++i)if(Gone(added,i) && tick[i]<=time)out|=Bit(i);
        return out;
    }
};
}
