#include "Desk/FieldLink.h"
#include "WebSocketsModule.h"
#include "IWebSocket.h"
#include "Misc/CommandLine.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
namespace
{
const TCHAR* RefusalText(int Failure)
{
    switch(Wire::Fault(Failure))
    {
    case Wire::Fault::Version:return TEXT("Different version. Download the latest playtest.");
    case Wire::Fault::Missing:return TEXT("Room not found. Check the six characters with your host.");
    case Wire::Fault::Full:return TEXT("All six places in this squad match are taken.");
    case Wire::Fault::Taken:return TEXT("Someone took that kit. Pick another seat.");
    case Wire::Fault::Owner:return TEXT("Only the host can change the district or start a round.");
    case Wire::Fault::Busy:return TEXT("The host is busy. Try again in a moment.");
    case Wire::Fault::Closed:return TEXT("Round over. Wait for the host to reopen the room.");
    case Wire::Fault::Unready:return TEXT("The server is starting. Try again shortly.");
    default:return TEXT("This selection is unavailable. Check the room and try again.");
    }
}
}
FFieldLink::~FFieldLink(){Drop();}
void FFieldLink::Drop()
{
    if(Socket)
    {
        Socket->OnConnected().Clear();
        Socket->OnRawMessage().Clear();
        Socket->OnConnectionError().Clear();
        Socket->OnClosed().Clear();
        if(Socket->IsConnected()) Send(Wire::Leave);
        Socket->Close();
        Socket.Reset();
    }
    Room={};
    Buffer.Reset();Speech.Reset();Inbox.Reset();
}
void FFieldLink::Problem(const FString& Text)
{
    if(Fault.IsEmpty()) Fault=Text;
}
void FFieldLink::Call(int Map,int Seat,const FString& Invite,const FString& Tag,bool Houses)
{
    Drop();
    Fault.Reset();Tip.Reset();
    Heard=SampleTime=FPlatformTime::Seconds();
    SentPing=-20.;LastFrame=0.;PingSamples=0;LastPing=0.;
    FString Endpoint=TEXT("wss://tanks.sterkowitz.com/ruins/play");
    // The unattended multi-process test may point at a local worker.
    // Interactive launches always use the encrypted match service.
    int32 Port=0;
    const auto* Args=FCommandLine::Get();
    if(FApp::IsUnattended() && FParse::Param(Args,TEXT("DispatchSquad")) &&
        FParse::Value(Args,TEXT("LoopbackPort="),Port) && Port>1023 && Port<65536)
        Endpoint=FString::Printf(TEXT("ws://127.0.0.1:%d/ruins/play"),Port);
    Socket=FWebSocketsModule::Get().CreateWebSocket(Endpoint);
    Socket->SetTextMessageMemoryLimit(1024);
    TWeakPtr<FFieldLink> Weak=AsShared();
    Socket->OnConnected().AddLambda([Weak,Map,Seat,Invite,Tag,Houses]()
    {
        auto Self=Weak.Pin();
        if(!Self)return;
        Wire::Writer Out;
        if(Invite.IsEmpty())
        {
            Out.U8(Wire::Host);Out.U8(Houses?Wire::HouseVersion:Wire::Version);Out.U8(Map);Out.U8(Seat);
        }
        else
        {
            Out.U8(Wire::Join);Out.U8(Wire::HouseVersion);Out.U8(255);
            for(TCHAR C:Invite) Out.U8(int(C));
        }
        for(TCHAR C:Tag)Out.U8(int(C));
        Self->Post(Out.data.data(),int(Out.data.size()));
    });
    Socket->OnConnectionError().AddLambda([Weak](const FString&)
    {
        if(auto Self=Weak.Pin()) Self->Problem(TEXT("Can't reach the match server. Retry or play offline."));
    });
    Socket->OnClosed().AddLambda([Weak](int32,const FString&,bool)
    {
        if(auto Self=Weak.Pin())Self->Problem(TEXT("Connection closed. Join again with the room code."));
    });
    Socket->OnRawMessage().AddLambda([Weak](const void* Data,SIZE_T Size,SIZE_T Left)
    {
        if(auto Self=Weak.Pin())Self->Bytes(Data,Size,Left);
    });
    Socket->Connect();
}
void FFieldLink::Maintain()
{
    if(!Socket || !Fault.IsEmpty())return;
    const double Now=FPlatformTime::Seconds();
    if(Quiet()>12.) {Problem(TEXT("Connection timed out. Rejoin with your room code."));return;}
    if(Socket->IsConnected() && Now-SentPing>.848)
    {
        Wire::Writer Out;Out.U8(Wire::Ping);Out.U32(++Stamp);
        Post(Out.data.data(),int(Out.data.size()));
        SentPing=Now;
    }
    const double Dt=Now-SampleTime;
    if(Dt>=1.)
    {
        ReceivedRate=Incoming/Dt;
        SentRate=Outgoing/Dt;
        Incoming=Outgoing=0;SampleTime=Now;
    }
}
void FFieldLink::Post(const uint8* Data,int Size)
{
    if(!Socket||!Socket->IsConnected())return;
    Socket->Send(Data,Size,true);Outgoing+=Size;
}
void FFieldLink::Send(const Input& Command)
{
    Wire::Writer Out;
    Out.data.reserve(Room.Houses?Wire::HouseInputSize:Wire::InputSize);
    Wire::Encode(Out,Command,Room.Houses);
    Post(Out.data.data(),int(Out.data.size()));
}
void FFieldLink::Send(Wire::Op Order,int Arg)
{
    const uint8 data[]{uint8(Order),uint8(Arg)};
    Post(data,Arg<0?1:2);
}
void FFieldLink::Send(const Radio::Block& Encoded)
{
    uint8 data[Radio::Length+1]{Wire::Voice};
    FMemory::Memcpy(data+1,Encoded.data(),Radio::Length);
    Post(data,sizeof(data));
}
void FFieldLink::Bytes(const void* Data,SIZE_T Size,SIZE_T Pending)
{
    if(!Fault.IsEmpty()||!Socket)return;
    if(Size>Wire::MaxFrame || Pending>Wire::MaxFrame || Size+Pending+Buffer.Num()>Wire::MaxFrame)
    {
        Problem(TEXT("Packet size mismatch. Check your game version."));return;
    }
    Heard=FPlatformTime::Seconds();
    Incoming+=int(Size);
    if(Size)Buffer.Append(static_cast<const uint8*>(Data),int(Size));
    if(Pending==0)
    {
        if(!Buffer.IsEmpty())Parse({Buffer.GetData(),size_t(Buffer.Num())});
        Buffer.Reset();
    }
}
void FFieldLink::Parse(std::span<const uint8> Data)
{
    Wire::Reader In{Data};
    switch(In.U8())
    {
    case Wire::Pong:
        if(In.U32()==Stamp && In.End())
        {
            const double Sample=FMath::Clamp((Heard-SentPing)*1000.,.1,3000.);
            LastPing=Sample;++PingSamples;
            PingMs=PingMs>0.?PingMs+.36*(Sample-PingMs):Sample;
        }
        return;
    case Wire::Reject:
        if(Room.Member())Tip=RefusalText(In.U8());
        else Problem(RefusalText(In.U8()));
        return;
    case Wire::Roster:
    {
        const int Protocol=In.U8();
        if(Protocol!=Wire::Version && Protocol!=Wire::HouseVersion)break;
        FSeats New;
        New.Houses=Protocol==Wire::HouseVersion;
        New.Own=In.U8();New.Host=In.U8();New.Map=In.U8();New.Humans=In.U8();New.Status=In.U8();
        for(int i=0;i<Wire::Invite;++i)
        {
            const TCHAR Letter=TCHAR(In.U8());
            if(!FChar::IsAlnum(Letter))return Problem(TEXT("Invalid room code from server."));
            New.Code.AppendChar(Letter);
        }
        for(auto& Name:New.Names)
        {
            bool end=false;
            for(int j=0;j<Wire::TagLength;++j)
            {
                const int ch=In.U8();
                if(!ch){end=true;continue;}
                if(end||!Wire::TagLetter(ch))return Problem(TEXT("Invalid call sign."));
                Name.AppendChar(TCHAR(ch));
            }
        }
        if(!In.End() || New.Own>=Players || New.Host>=Players || New.Map>=DistrictCount ||
            (New.Houses && New.Map!=Tenements) || (Room.Member() && Room.Houses!=New.Houses) ||
            New.Status>2 || New.Humans>=64 || !New.Human(New.Own) || !New.Human(New.Host))break;
        if(!New.Status) {Inbox.Reset();LastFrame=0.;}
        Room=MoveTemp(New);
        ++RosterId;
        return;
    }
    case Wire::Frame:
    {
        if(!Room.Member()||!Room.Status)break;
        Wire::Message Sample;
        if(!Wire::Decode(Data,Sample) || Sample.round.map!=Room.Map || bool(Sample.house)!=Room.Houses)break;
        if(LastFrame>0.)JitterMs+=.094*(FMath::Abs((Heard-LastFrame)*1000.-40.)-JitterMs);
        LastFrame=Heard;
        if(Inbox.Num()>=16){Inbox.RemoveAt(0,1,EAllowShrinking::No);++Lost;}
        Inbox.Add(MoveTemp(Sample));++Count;
        return;
    }
    case Wire::Radio:
    {
        const int From=In.U8();
        if(Data.size()!=Radio::Length+2 || From>=Players || !Room.Member() ||
            From==Room.Own || Team(From)!=Team(Room.Own) || Data[4]>88)return;
        if(Speech.Num()>=18)Speech.RemoveAt(0,1,EAllowShrinking::No);
        auto& Part=Speech.AddDefaulted_GetRef();
        Part.Slot=From;
        FMemory::Memcpy(Part.Data.data(),Data.data()+2,Radio::Length);
        ++RadioPackets;
        return;
    }
    default:break;
    }
    Problem(TEXT("Different match data. Make sure everyone has the latest build."));
}
}
