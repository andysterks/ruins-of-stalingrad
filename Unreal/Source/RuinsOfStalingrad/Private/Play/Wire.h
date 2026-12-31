#pragma once
#include "Play/Rules.h"
#include <memory>

namespace Volga::Play { struct HouseTrial; }

namespace Volga::Play::Wire
{
constexpr int Version=4, HouseVersion=5, Invite=6, TagLength=8, MaxFrame=8192, InputSize=19;
constexpr int HouseInputSize=InputSize+5;
struct HouseFrame;
inline bool TagLetter(int c) {return (c>='A'&&c<='Z')||(c>='0'&&c<='9');}
enum Op : uint8_t
{
    Host=1,Join=2,Seat=3,DistrictVote=4,Launch=5,Reform=6,Leave=7,Move=8,Voice=9,Ping=10,
    Roster=128,Reject=129,Frame=130,Radio=131,Pong=132
};
enum class Fault : uint8_t
{
    Version=1,Missing,Full,Taken,Owner,Busy,Closed,BadData,Unready
};
struct Writer
{
    std::vector<uint8_t> data;
    void U8(int v){data.push_back(uint8_t(v));}
    void U16(int v){U8(v);U8(uint16_t(v)>>8);}
    void U32(uint32_t v){U16(int(v&65535u));U16(int(v>>16));}
    void Coord(double v,double s=100.){U16(int(std::lround(Clamp(v*s,-32767.,32767.))));}
    void Pos(Vec p,double scale=100.){Coord(p.x,scale);Coord(p.y,scale);Coord(p.z,scale);}
    void Unit8(double x){U8(int(std::lround(255.*Clamp(x))));}
    void Time(double x){U16(int(std::lround(Clamp(x*100.,0.,65535.))));}
};
struct Reader
{
    std::span<const uint8_t> data;
    size_t cursor=0;
    bool ok=true;
    int U8()
    {
        if(cursor>=data.size()){ok=false;return 0;}
        return data[cursor++];
    }
    int U16(){const int a=U8();return a+(U8()<<8);}
    uint32_t U32(){const uint32_t a=uint32_t(U16());return a+(uint32_t(U16())<<16);}
    double Coord(double s=100.){return double(int16_t(U16()))/s;}
    Vec Pos(double s=100.){return {Coord(s),Coord(s),Coord(s)};}
    double Unit8(){return U8()/255.;}
    double Time(){return U16()*.01;}
    bool End() const {return ok && cursor==data.size();}
};
struct Message
{
    Round round;
    std::array<uint32_t,Players> ack{};
    Events effects;
    std::shared_ptr<HouseFrame> house;
};
void Encode(Writer& out,const Input& cmd,bool houses=false);
bool Decode(std::span<const uint8_t> bytes,Input& cmd,bool houses=false);
void Encode(Writer& out,const Round& state,const std::array<uint32_t,Players>& acks,const Events& events,const HouseTrial* houses=nullptr);
bool Decode(std::span<const uint8_t> bytes,Message& sample);
}
