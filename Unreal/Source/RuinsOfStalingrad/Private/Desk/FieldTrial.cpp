#include "Desk/DispatchTest.h"
#include "Desk/HouseSite.h"
#include "Desk/HouseSurface.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
namespace
{
constexpr uint32 BenchSignature=0x44535031;
constexpr uint32 HouseHandoffTick=450;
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
    if(now-Time>((CompleteRound || Seats==2)?612.:142.) ||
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
            &&(Seats==6||Seats==2||(Seats==1&&FParse::Param(args,TEXT("FullMatch"))))&&Peer>=0&&Peer<Seats)
            Bench=FPlatformMemory::MapNamedSharedMemoryRegion(key.ToString(EGuidFormats::DigitsWithHyphensInBraces),false,
                FPlatformMemory::ESharedMemoryAccess::Read|FPlatformMemory::ESharedMemoryAccess::Write,64);
        if(!Bench || *static_cast<const uint32*>(Bench->GetAddress())!=BenchSignature)
        {
            Expect(false,TEXT("Missing launcher for the peer test"));Finish();return;
        }
        // A NullRHI client can exceed 5,000 frames/sec. WorldSettings
        // clamps each tick to at least 0.5 ms, which would run its clock
        // and controls faster than wall time. Pace just these test guests.
        if(GEngine && FParse::Param(args,TEXT("nullrhi")))GEngine->SetMaxFPS(90.f);
        CompleteRound=FParse::Param(args,TEXT("FullMatch"));
        CheckMixer=FParse::Param(args,TEXT("CheckMixer"));
        G.Preferences.Tag=FString::Printf(TEXT("DELTA%d"),Peer+1);
        if(!Peer){G.Act(A::Private);G.Act(A::Mode,FParse::Param(args,TEXT("HoldHouse"))?1:0);G.Act(A::Seat,0);G.Act(A::Start);phase(Connecting);}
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
    // A lost host can leave the rest of a full-match drill waiting at its
    // end barrier. Only the short handover test expects anyone to leave.
    if((CompleteRound || Seats==2) && Phase>=Launching && Phase<=Reforming &&
        Joined(room.Humans)!=Seats)
    {
        Expect(false,TEXT("Participant disconnected during full-match test"));
        G.Front();phase(Leaving);return;
    }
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
            Expect(room.Houses==FParse::Param(FCommandLine::Get(),TEXT("HoldHouse")) && G.HoldMode==room.Houses,
                TEXT("All peers see the chosen rules"));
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
        if(Seats==2 || CompleteRound)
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
    if(Phase==Returned)
    {
        for(int i=0;i<Seats;++i)if(!static_cast<volatile uint8*>(shared)[36+i])return;
        G.Front();phase(Leaving);
    }
    if(!G.Picture || !G.Picture->started || !G.Stage)return;
    const auto& round=G.Picture->authority;
    if(Phase<InPlay)
    {
        Expect(round.map==Index&&room.Human(G.Slot)&&!G.Local,TEXT("Online match started on the correct map"));
        Expect((G.Owner.Site->House!=nullptr)==room.Houses && round.tramStarts==room.Houses,TEXT("Correct starting lines and scenery"));
        phase(InPlay);
    }
    if(Phase==InPlay || Phase==CameBack)
    {
        if(Phase==CameBack || !room.Human(0))Relieved=true;
        if(Relieved&&room.Host!=0)Transferred=true;
        const bool duo=Seats==2;
        ObserveClock(now);
        if(round.tick>Tick)
        {
            MaxGap=FMath::Max(MaxGap,Tick?double(round.tick-Tick)*20.:0.);
            Tick=round.tick;Latency+=client->PingMs;++Pulses;
        }
        const auto& me=round.men[G.Slot];
        if(!round.InHome(G.Slot) && me.Alive())Motion=1;
        if(client->PingSamples>uint32(Pings.Num()))Pings.Add(client->LastPing);
        if(round.Live())
        {
            if(CompleteRound) PlayRound();
            else
            {
                March();
                if(Seats==6 && StanceStep<8 && Tick<430)StanceKeys();
            }
            if(room.Houses)SupportDrill();
        }
        if(round.tick>=255 && round.tick<424 && Seats==6 && now-LastRadio>.04 && Voices<25)
        {
            Tone();
            LastRadio=now;++Voices;
        }
        for(int j=0;j<Players;++j)if(G.Radio.Speaking(j))Heard|=1<<j;
        Clips=FMath::Max(Clips,G.Radio.Played);
        if(!Peer&&round.tick>=267 && !Shots)Photo();
        if(!Peer&&round.tick>=412 && Shots==1)Photo();
        if(!Peer&&round.tick>=551 && Shots==2)Photo();
        if(!duo && !CompleteRound && !Peer && Phase==InPlay && round.tick>=(room.Houses?HouseHandoffTick:620u))
        {
            Proof();
            Expect(G.Host(),TEXT("Host is still in control"));
            PreviousFrame=0.;
            PreviousSkips=0;
            G.Front();
            phase(Gone);return;
        }
        if(!duo&&!CompleteRound&&round.tick>(room.Houses?1700u:967u))
        {
            if(Peer!=0)Proof();
            if(room.Houses)CheckHouses();
            Expect(Relieved && Transferred && Joined(room.Humans)==Seats,TEXT("Host handed off, bot filled in, peer rejoined"));
            Expect(round.tick>950&&G.Page==EPage::Playing,TEXT("Round continued after reconnect"));
            shared[20+Peer]=1;
            phase(Barrier);
        }
        if((duo || CompleteRound)&&G.Page==EPage::Finished)
        {
            Record+=FString::Printf(TEXT("End score %d-%d  ticks %d   final deliveries %d\n"),round.teams[0].score,
                round.teams[1].score,int(round.tick),round.teams[0].score+round.teams[1].score);
            int kills=0,deaths=0,deliveries=0;
            for(const auto& stats:round.stats)
            {
                kills+=stats.kills;deaths+=stats.deaths;deliveries+=stats.delivered;
            }
            Record+=FString::Printf(TEXT("Totals kills %d losses %d deliveries %d\n"),kills,deaths,deliveries);
            Expect(deliveries==round.teams[0].score+round.teams[1].score,TEXT("Team and individual deliveries agree"));
            if(CompleteRound)
            {
                Expect(Joined(room.Humans)==Seats,TEXT("All clients still connected at victory"));
                Expect(kills>0 && deaths>=kills,TEXT("Live hits and casualties across clients"));
            }
            Proof();
            Expect(round.phase==Victory,TEXT("Online round ended in the game"));
            if(room.Houses)CheckHouses();
            if(!Peer)Photo();
            shared[20+Peer]=1;
            phase(Barrier);
        }
    }
}
void FDispatchTest::PlayRound()
{
    // Only enabled with the local test launcher's private, ephemeral ticket.
    // Run the normal offline bot's movement and aim through the same input
    // packets, prediction, audiovisual feedback and server rules as a player.
    const auto& round=G.Picture->display;
    const auto& p=round.men[G.Slot];
    if(!p.Alive())return;
    if(p.spawn!=Life)
    {
        Life=p.spawn;
        Pilot.Reset(189478u+round.tick+Life*44579u,G.Slot);
        NextOrder=G.Lifetime;
    }
    NextOrder=FMath::Max(NextOrder,G.Lifetime-.079);
    const auto& field=*G.Owner.Site->Land;
    auto taps=G.Controls.tap;
    while(G.Lifetime+.000001>=NextOrder)
    {
        auto* lab=G.Owner.Site->House.Get();
        Vec post{};
        if(lab)
        {
            const double side=Team(G.Slot)?1.:-1.;
            post={side*(Class(G.Slot)==Volga::Play::Rifle?8.3:Class(G.Slot)==Leader?-8.3:0.),
                lab->Trial.house.goal==Breakage::West17?-17.81:17.81,0.};
        }
        Pilot.last=Pilot.Decide(G.Slot,round,field,lab?&post:nullptr);
        if(lab)Pilot.last.tap&=~uint16_t(BringBarrage);
        taps|=Pilot.last.tap;
        NextOrder+=TickTime;
    }
    G.Controls=Pilot.last;
    G.Controls.tap=taps;
    G.Aim={G.Controls.yaw,G.Controls.pitch};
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
        Track=arena.walk.Route(arena.floor,player.pos,G.HoldMode?round.bag:Block(Index).pickups[0]);
        Waypoint=0;
    }
    while(Waypoint<int(Track.steps.size()) && (Track.steps[Waypoint]-player.pos).FlatSq()<.1521)++Waypoint;
    // The short house drill disconnects the host mid-flight. Give the
    // six clients time to exchange gunfire before it checks its event log.
    const uint32 firstShot=G.HoldMode && Seats==6 ? HouseHandoffTick-65u : 512u;
    if(Waypoint<int(Track.steps.size()) && (Tick<firstShot || (Tick<512 && round.InHome(G.Slot))))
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
void FDispatchTest::SupportDrill()
{
    const auto* lab=G.Owner.Site->House.Get();
    if(!lab || Class(G.Slot)!=Leader || Tick<312 || !G.Picture->authority.men[G.Slot].Alive())return;
    const auto& t=lab->Trial;
    auto& order=G.Controls;
    const int squad=Team(G.Slot);
    // Wait for the actual replicated timers. The handover test changes
    // hosts while the first aircraft is in flight. The full round then
    // alternates aircraft and both batteries until the stocks run out.
    if(!squad && !t.flights[0] && t.AirReady(0))
    {
        order.air=AirRequest::MapDive;
        order.mark={0.,-14.,0.};
    }
    else if(squad && t.flights[0] && !t.barrages[1] && t.BarrageReady(1))
    {
        order.air=AirRequest::MapMortars;
        order.mark={0.,14.,0.};
    }
    else if(CompleteRound && (Seats==1 || t.barrages[1]))
    {
        const double side=squad?1.:-1.;
        if(t.AirReady(squad))
        {
            const int n=t.flights[squad];
            order.air=(n==2 || n==4)?AirRequest::MapDive:AirRequest::MapPass;
            order.mark={side*(n*6.-10.),side*(n==2?18.:4.),0.};
        }
        else if(t.BarrageReady(squad))
        {
            const int n=t.barrages[squad];
            order.air=(n+squad)%2?AirRequest::MapMortars:AirRequest::MapArtillery;
            order.mark={side*(11.-n*10.),side*3.,0.};
        }
    }
}
void FDispatchTest::CheckHouses()
{
    auto* lab=G.Owner.Site->House.Get();
    if(!lab){Expect(false,TEXT("Missing Twin Houses scene"));return;}
    const auto& t=lab->Trial;
    uint32 digest=2166136261u;
    for(auto h:Breakage::Both)
        for(int k=0;k<Breakage::Amount;++k)
            digest=(digest^uint32(t.structures[h].lost[k]))*16777619u;
    digest=(digest^t.tram)*16777619u;
    for(const auto& hole:t.craters)
        for(double d:{hole.spot.x,hole.spot.y,hole.radius})digest=(digest^uint32(FMath::RoundToInt(d*1000.)))*16777619u;
    Record+=FString::Printf(TEXT("House %d / owner %d / orders %d / air %d %d / barrages %d %d / craters %d / geometry %08x\n"),
        Breakage::Number(t.house.goal),int(t.house.owner),int(t.orders),int(t.flights[0]),int(t.flights[1]),
        int(t.barrages[0]),int(t.barrages[1]),int(t.craters.size()),digest);
    Record+=FString::Printf(TEXT("Terrain swaps=%d deferred=%d maxSlipMs=%d\n"),
        lab->Swaps,lab->Deferred,lab->MaxSlip*1000/TickRate);
    if(!t.busy)Expect(CheckStreetSurface(*lab),TEXT("Terrain and collision match confirmed damage"));
    Expect(t.live && t.structures[Breakage::West17].lost.any() && t.flights[0]>0,
        TEXT("House 17 collapse visible even after a late join"));
    if(Seats>=2)Expect(t.barrages[1] && (CompleteRound || !t.busy),TEXT("Opposing barrage resolved on all clients"));
    if(CompleteRound)
    {
        const auto& state=G.Picture->authority;
        Expect(t.house.owner==state.winner && state.carrier<0,TEXT("Capture winner agrees with final control"));
        if(Seats>=2)Expect(t.flights[1] && t.barrages[0],TEXT("Both squads issued mixed support"));
        if(Seats==6)Expect(t.flights[0]==5 && t.flights[1]==5 && t.barrages[0]==3 && t.barrages[1]==3 &&
            t.orders==16,TEXT("Both leaders spent five flights and three barrages"));
    }
}
void FDispatchTest::ObserveClock(double now)
{
    const auto& state=G.Picture->authority;
    auto& period=state.phase==Muster?Countdown:Combat;
    period.Skipped+=G.Online->Lost-PreviousSkips;
    PreviousSkips=G.Online->Lost;
    if(PreviousFrame>0.)
    {
        const double frame=(now-PreviousFrame)*1000.;
        // FGame::Frame ends at LastFrame. Its remaining time covers work
        // elsewhere in the engine, rendering, pacing and OS scheduling.
        const double game=FMath::Clamp((G.LastFrame-PreviousFrame)*1000.,0.,frame);
        period.GameMax=FMath::Max(period.GameMax,game);
        if(frame>80. && ++period.LongFrames<=12)
            Record+=FString::Printf(TEXT("Interval tick=%u total=%.1fms game=%.1fms other=%.1fms hp=%d\n"),
                state.tick,frame,game,frame-game,state.men[G.Slot].hp);
        if(frame>period.PeakFrame)
        {
            period.PeakFrame=frame;
            period.WorstFrameAt=state.tick;
        }
        if(state.tick>Tick)
        {
            const double step=double(state.tick-Tick)*TickTime*1000.;
            if(step>period.PeakStep)
            {
                period.PeakStep=step;
                period.WorstStepAt=state.tick;
            }
        }
        period.Wall.Add(frame);
    }
    PreviousFrame=now;
}
void FDispatchTest::ReportClock(const TCHAR* name,FIntervals& intervals)
{
    const int n=intervals.Wall.Num();
    if(!n)return;
    intervals.Wall.Sort();
    Record+=FString::Printf(TEXT("Clock %s n=%d p99=%.1fms maxFrame=%.1fms atTick=%u maxAdvance=%.0fms atTick=%u skipped=%d gameMax=%.1fms over80=%d\n"),
        name,n,intervals.Wall[int(n*.99)],intervals.PeakFrame,intervals.WorstFrameAt,
        intervals.PeakStep,intervals.WorstStepAt,intervals.Skipped,intervals.GameMax,intervals.LongFrames);
}
void FDispatchTest::Proof()
{
    const auto& socket=*G.Online;
    Record+=FString::Printf(TEXT("Seat %d  district %d  frames %d  drops %d  RTT %.1fms  peak gap %.0fms  in %.1fKB/s  out %.1fKB/s   spoke %d  received %d  fired %d\n"),
        G.Slot,G.Map,socket.Count,socket.Lost,Latency/FMath::Max(1,Pulses),MaxGap,socket.ReceivedRate*.001,socket.SentRate*.001,Voices,Clips,G.Stage->Bullets);
    ReportClock(TEXT("countdown"),Countdown);
    ReportClock(TEXT("live"),Combat);
    if(!Pings.IsEmpty())
    {
        Pings.Sort();
        Record+=FString::Printf(TEXT("Latency n=%d p50=%.1fms p95=%.1fms queuedAudio=%d\n"),
            Pings.Num(),Pings[Pings.Num()/2],Pings[Pings.Num()*95/100],G.Radio.Queued);
    }
    Expect(G.Radio.Captured==Voices && !G.Radio.Device && !G.Radio.Talking && !G.Radio.Fill,
        TEXT("Only the expected test audio was transmitted and push-to-talk released cleanly"));
    Expect(socket.Count>215 && socket.PingMs>0. && socket.Fault.IsEmpty(),TEXT("Live snapshot stream and RTT"));
    Expect(Motion!=0,TEXT("Movement acknowledged outside safe spawn"));
    Expect(G.Stage->Bullets>0,TEXT("Gunfire received at the client"));
    if(Seats==6)
    {
        if(!CompleteRound)Expect(StanceStep==8,FString::Printf(
            TEXT("Server confirmed sprint, C, Z and fresh sprint (%d/8)"),StanceStep));
        const int mask=Team(G.Slot)?42:21;
        if(CheckMixer)Expect(G.Radio.Queued>=44,TEXT("Audio components accepted the squad test signal"));
        Expect(Voices==25&&Clips>=44&&Heard==(mask&~(1<<G.Slot)),TEXT("Only the two squadmates heard over the radio"));
    }
}
}
