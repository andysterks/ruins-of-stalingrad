#include "Desk/DispatchTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
namespace
{
constexpr uint32 BenchSignature=0x44535031;
enum StageId { Waiting, Connecting, SeatsOpen, Launching, InPlay, Gone, CameBack, Leaving, Barrier, Reforming, Returned };
int Joined(int humans)
{
    int count=0;
    for(int i=0;i<Players;++i)count+=int((humans&(1<<i))!=0);
    return count;
}
}
// The test launcher opens a short-lived, randomly named mapping. Pass the
// invitation in memory only. Neither the command line nor the reports hold it.
// Only a test host creates a room. No room code can be supplied by a flag.
void FDispatchTest::Network()
{
    using A=EAction;
    const double now=FPlatformTime::Seconds();
    const auto phase=[&](int state){Phase=state;PhaseStart=now;};
    if(Step<11)return;
    if(Phase==Leaving)
    {
        if(now-PhaseStart>.49)Finish();
        return;
    }
    if(now-Time>(Seats==2?612.:102.) ||
        (!G.Online && Phase!=Waiting && Phase!=Gone))
    {
        Expect(false,G.Note.IsEmpty()?FString::Printf(TEXT("Session timed out in phase %d"),Phase):G.Note);
        G.Front();
        phase(Leaving);return;
    }
    if(!Bench)
    {
        FString id;
        FGuid key;
        const auto* args=FCommandLine::Get();
        if(FParse::Value(args,TEXT("Drill="),id)&&FGuid::Parse(id,key) &&
            FParse::Value(args,TEXT("Peer="),Peer)&&FParse::Value(args,TEXT("Peers="),Seats)
            &&(Seats==6||Seats==2)&&Peer>=0&&Peer<Seats)
            Bench=FPlatformMemory::MapNamedSharedMemoryRegion(key.ToString(EGuidFormats::DigitsWithHyphensInBraces),false,
                FPlatformMemory::ESharedMemoryAccess::Read|FPlatformMemory::ESharedMemoryAccess::Write,64);
        if(!Bench || *static_cast<const uint32*>(Bench->GetAddress())!=BenchSignature)
        {
            Expect(false,TEXT("Missing launcher for the peer test"));Finish();return;
        }
        G.Preferences.Tag=FString::Printf(TEXT("DELTA%d"),Peer+1);
        if(!Peer){G.Act(A::Private);G.Act(A::Seat,0);G.Act(A::Start);phase(Connecting);}
    }
    auto* shared=static_cast<uint8*>(Bench->GetAddress());
    auto& client=G.Online;
    if(Phase==Waiting||Phase==Gone)
    {
        if(Phase==Gone&&now-PhaseStart<2.0)return;
        if(FPlatformAtomics::InterlockedCompareExchange(reinterpret_cast<volatile int32*>(shared+4),0,0)==0)return;
        FString invite;
        for(int i=0;i<Wire::Invite;++i)
        {
            const auto c=shared[i+8];
            if(!FChar::IsAlnum(TCHAR(c))){Expect(false,TEXT("Bad test ticket"));Finish();return;}
            invite.AppendChar(TCHAR(c));
        }
        G.Act(A::Join);G.Entry=invite;G.Act(A::Start);
        phase(Phase==Gone?CameBack:Connecting);
    }
    if(!client||!client->Ready())return;
    const auto& room=client->Room;
    if(Phase==Connecting && G.Page==EPage::Room)
    {
        if(Peer==0)
        {
            Expect(room.Owns()&&room.Code.Len()==Wire::Invite,TEXT("Host received an invite"));
            for(int n=0;n<Wire::Invite;++n)shared[n+8]=uint8(room.Code[n]);
            FPlatformAtomics::InterlockedExchange(reinterpret_cast<volatile int32*>(shared+4),1);
        }
        phase(SeatsOpen);
        return;
    }
    if(Phase==SeatsOpen && Joined(room.Humans)==Seats && now-PhaseStart>.49)
    {
        if(!Peer && room.Map!=Index)
        {
            if(!Called){G.Act(A::Map,Index);Called=true;}
        }
        else if(room.Map==Index)
        {
            Expect(room.Map==Index,TEXT("All peers see the selected district"));
            bool tags=G.DisplayName(room.Own)==G.Preferences.Tag;
            for(int slot=0;slot<Players;++slot)
                if(room.Human(slot)!=room.Names[slot].StartsWith(TEXT("DELTA")))tags=false;
            Expect(tags,TEXT("Call signs stay with the correct human seats"));
            phase(Launching);
        }
    }
    if(!Peer && Phase==Launching && G.Page==EPage::Room && now-PhaseStart>1.34 && !Wait)
    {
        Expect(room.Owns()&&Joined(room.Humans)==Seats,TEXT("Lobby filled before launch"));
        G.Act(A::Start);++Wait;
    }
    if(Phase==Barrier)
    {
        for(int i=0;i<Seats;++i)if(!static_cast<volatile uint8*>(shared)[20+i])return;
        if(Seats==2)
        {
            if(!Peer&&now-PhaseStart>1.&&G.Page==EPage::Finished){G.Act(A::Rematch);phase(Reforming);}
            if(Peer&&G.Page==EPage::Room)phase(Reforming);
            return;
        }
        G.Front();phase(Leaving);return;
    }
    if(Phase==Reforming && G.Page==EPage::Room)
    {
        Expect(!G.Stage && !G.Picture && G.Online->Ready(),TEXT("Returned to the same room for a rematch"));
        shared[36+Peer]=1;
        phase(Returned);
    }
    if(Phase==Returned && shared[36] && shared[37])
    {
        G.Front();phase(Leaving);
    }
    if(!G.Picture || !G.Picture->started || !G.Stage)return;
    const auto& round=G.Picture->authority;
    if(Phase<InPlay)
    {
        Expect(round.map==Index&&room.Human(G.Slot)&&!G.Local,TEXT("Online match started on the correct map"));
        phase(InPlay);
    }
    if(Phase==InPlay || Phase==CameBack)
    {
        if(Phase==CameBack || !room.Human(0))Relieved=true;
        if(Relieved&&room.Host!=0)Transferred=true;
        const bool duo=Seats==2;
        if(round.tick>Tick)
        {
            MaxGap=FMath::Max(MaxGap,Tick?double(round.tick-Tick)*20.:0.);
            Tick=round.tick;Latency+=client->PingMs;++Pulses;
        }
        const auto& me=round.men[G.Slot];
        if(!round.InHome(G.Slot) && me.Alive())Motion=1;
        if(round.Live())March();
        if(round.tick>=255 && round.tick<424 && !duo && now-LastRadio>.04 && Voices<25)
        {
            // An attenuated test tone exercises normal voice encode, receive,
            // and peer filtering. An unattended run never opens a microphone.
            Radio::Audio tone;
            for(int j=0;j<Radio::Samples;++j)tone[j]=int16(1123.*std::sin((j+Voices*Radio::Samples)*Pi*2.*(320+G.Slot*50)/Radio::Rate));
            client->Send(Radio::Encode(tone));
            LastRadio=now;++Voices;
        }
        for(int j=0;j<Players;++j)if(G.Radio.Speaking(j))Heard|=1<<j;
        Clips=FMath::Max(Clips,G.Radio.Played);
        if(!Peer&&round.tick>=267 && !Shots)Photo();
        if(!Peer&&round.tick>=412 && Shots==1)Photo();
        if(!Peer&&round.tick>=551 && Shots==2)Photo();
        if(!duo && !Peer && Phase==InPlay && round.tick>=620)
        {
            Proof();
            Expect(G.Host(),TEXT("Host is still in control"));
            G.Front();
            phase(Gone);return;
        }
        if(!duo&&round.tick>967)
        {
            if(Peer!=0)Proof();
            Expect(Relieved && Transferred && Joined(room.Humans)==Seats,TEXT("Host handed off, bot filled in, peer rejoined"));
            Expect(round.tick>950&&G.Page==EPage::Playing,TEXT("Round continued after reconnect"));
            shared[20+Peer]=1;
            phase(Barrier);
        }
        if(duo&&G.Page==EPage::Finished)
        {
            Record+=FString::Printf(TEXT("End score %d-%d  ticks %d   final deliveries %d\n"),round.teams[0].score,
                round.teams[1].score,int(round.tick),round.stats[0].delivered+round.stats[1].delivered);
            Proof();
            Expect(round.phase==Victory,TEXT("Online round ended in the game"));
            if(!Peer)Photo();
            shared[20+Peer]=1;
            phase(Barrier);
        }
    }
}
void FDispatchTest::March()
{
    const auto& round=G.Picture->display;
    const auto& player=round.men[G.Slot];
    const auto& arena=*G.Owner.Site->Land;
    if(!player.Alive())return;
    auto& c=G.Controls;
    if(round.InHome(G.Slot)&&Track.steps.empty()&&Tick<570)
    {
        Track=arena.walk.Route(arena.floor,player.pos,Block(Index).pickups[0]);
        Waypoint=0;
    }
    while(Waypoint<int(Track.steps.size()) && (Track.steps[Waypoint]-player.pos).FlatSq()<.1521)++Waypoint;
    if(Waypoint<int(Track.steps.size()) && Tick<512)
    {
        G.Aim={(Track.steps[Waypoint]-player.pos).Heading(),-.088};
        c.forward=1.;c.held=Sprint;
    }
    else if(Tick<770)
    {
        c.held=HoldTrigger|AimIn;
        if(Tick%40u==0u)c.tap|=FirePress;
    }
    if(!round.InHome(G.Slot) && player.markWait<=0. && Tick<550)c.tap|=MarkPress;
    if(Tick>=790&&Tick<835)c.held|=HoldDuck;
}
void FDispatchTest::Proof()
{
    const auto& socket=*G.Online;
    Record+=FString::Printf(TEXT("Seat %d  district %d  frames %d  drops %d  RTT %.1fms  peak gap %.0fms  in %.1fKB/s  out %.1fKB/s   spoke %d  received %d  fired %d\n"),
        G.Slot,G.Map,socket.Count,socket.Lost,Latency/FMath::Max(1,Pulses),MaxGap,socket.ReceivedRate*.001,socket.SentRate*.001,Voices,Clips,G.Stage->Bullets);
    Expect(G.Radio.Captured==0,TEXT("Hardware microphone was not used"));
    Expect(socket.Count>215 && socket.PingMs>0. && socket.Fault.IsEmpty(),TEXT("Live snapshot stream and RTT"));
    Expect(Motion!=0,TEXT("Movement acknowledged outside safe spawn"));
    Expect(G.Stage->Bullets>0,TEXT("Gunfire received at the client"));
    if(Seats==6)
    {
        const int mask=Team(G.Slot)?42:21;
        Expect(Voices==25&&Clips>=44&&Heard==(mask&~(1<<G.Slot)),TEXT("Only the two squadmates heard over the radio"));
    }
}
}
