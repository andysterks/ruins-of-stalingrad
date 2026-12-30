#include "Play/Radio.h"
#include <algorithm>
#include <cstdlib>

namespace Volga::Play::Radio
{
namespace
{
constexpr int steps[]={
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,
    97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,
    658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,
    3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,
    13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
constexpr int shifts[]={-1,-1,-1,-1,2,4,6,8};
struct Predictor
{
    int sample=0,index=0;
    int16_t Add(int code)
    {
        const int step=steps[index];
        const int delta=(step>>3)+((code&4)?step:0)+((code&2)?step>>1:0)+((code&1)?step>>2:0);
        sample=std::clamp(sample+((code&8)?-delta:delta),-32768,32767);
        index=std::clamp(index+shifts[code&7],0,88);
        return int16_t(sample);
    }
};
}
Block Encode(std::span<const int16_t,Samples> input)
{
    Block packet{};
    int initial=0;
    for(int i=1;i<12;++i)initial=std::max(initial,std::abs(input[i]-input[i-1]));
    Predictor p{input[0],0};
    while(p.index<88 && steps[p.index]<initial) ++p.index;
    packet[0]=uint8_t(p.sample);
    packet[1]=uint8_t(uint16_t(p.sample)>>8);
    packet[2]=uint8_t(p.index);
    for(int i=1;i<Samples;++i)
    {
        const int delta=input[i]-p.sample,step=steps[p.index];
        int n=std::abs(delta),code=delta<0?8:0;
        if(n>=step){code|=4;n-=step;}
        if(n>=step/2){code|=2;n-=step/2;}
        if(n>=step/4)code|=1;
        p.Add(code);
        packet[3+(i-1)/2]|=uint8_t(code<<(4*((i-1)&1)));
    }
    return packet;
}
bool Decode(std::span<const uint8_t> packet,Audio& audio)
{
    if(packet.size()!=Length || packet[2]>88)return false;
    Predictor p{int16_t(packet[0]+256*packet[1]),packet[2]};
    audio[0]=int16_t(p.sample);
    for(int i=1;i<Samples;++i)
        audio[i]=p.Add((packet[3+(i-1)/2]>>(4*((i-1)&1)))&15);
    return true;
}
}
