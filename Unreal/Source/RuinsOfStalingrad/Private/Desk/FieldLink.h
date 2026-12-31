#pragma once
#include "CoreMinimal.h"
#include "Play/Radio.h"
#include "Play/Wire.h"

class IWebSocket;
namespace Dispatch
{
struct FSoundByte
{
    int Slot=0;
    Volga::Play::Radio::Block Data{};
};
struct FSeats
{
    int Own=0,Host=0,Map=0,Humans=0,Status=0;
    bool Houses=false;
    FString Code,Names[Volga::Play::Players];
    bool Member() const { return !Code.IsEmpty(); }
    bool Owns() const { return Own==Host; }
    bool Human(int Slot) const {return (Humans&(1<<Slot))!=0;}
};
class FFieldLink : public TSharedFromThis<FFieldLink>
{
public:
    ~FFieldLink();
    void Call(int Map,int Seat,const FString& Invite,const FString& Tag,bool Houses);
    void Drop();
    void Maintain();
    void Send(const Volga::Play::Input& Command);
    void Send(Volga::Play::Wire::Op Order,int Arg=-1);
    void Send(const Volga::Play::Radio::Block& Encoded);
    double Quiet() const {return FPlatformTime::Seconds()-Heard;}
    bool Ready() const {return Room.Member() && Fault.IsEmpty();}
    FSeats Room;
    FString Fault,Tip;
    TArray<Volga::Play::Wire::Message> Inbox;
    TArray<FSoundByte> Speech;
    double PingMs=0.,LastPing=0.,JitterMs=0.,ReceivedRate=0.,SentRate=0.;
    uint32 PingSamples=0;
    uint32 RosterId=0;
    int Count=0,Lost=0,RadioPackets=0;
private:
    TSharedPtr<IWebSocket> Socket;
    TArray<uint8> Buffer;
    double SentPing=-20.,Heard=0.,SampleTime=0.,LastFrame=0.;
    int Incoming=0,Outgoing=0;
    uint32 Stamp=0;
    void Post(const uint8* Data,int Size);
    void Bytes(const void* Data,SIZE_T Size,SIZE_T Pending);
    void Parse(std::span<const uint8> Data);
    void Problem(const FString& Text);
};
}
