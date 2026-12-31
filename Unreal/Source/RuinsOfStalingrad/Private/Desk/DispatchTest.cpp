#include "Desk/DispatchTest.h"
#include "Engine/Engine.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
namespace
{
bool Option(const TCHAR* flag){return FParse::Param(FCommandLine::Get(),flag);}
}
void FDispatchTest::Start(FGame& g)
{
    if(FApp::IsUnattended()&&Option(TEXT("RenderOffscreen"))&&
        (
#if WITH_EDITOR
        Option(TEXT("DispatchPortrait")) || Option(TEXT("DispatchScenes")) || Option(TEXT("DispatchReel")) ||
#endif
        Option(TEXT("DispatchTransit")) || Option(TEXT("DispatchKeys")) || Option(TEXT("DispatchReview")) || Option(TEXT("DispatchSights")) ||
        Option(TEXT("DispatchAuto")) || Option(TEXT("DispatchFalls")) || Option(TEXT("DispatchSquad"))))
        g.Survey=MakeShared<FDispatchTest>(g);
}
FDispatchTest::FDispatchTest(FGame& game):G(game)
{
    Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Dispatch"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    Mark=Time=FPlatformTime::Seconds();
    if(FApp::CanEverRender() && GDynamicRHI && RHIGetInterfaceType()==ERHIInterfaceType::D3D11)
        PreviousDraw=RHICreateGPUFence(TEXT("DispatchOffscreen"));
    // A frame limit changes how often the renderer runs. The simulation
    // still advances from elapsed time, just as in the desktop game.
    int32 cap=0;
    if(GEngine && Option(TEXT("DispatchAuto")) &&
       FParse::Value(FCommandLine::Get(),TEXT("TrialCap="),cap) && cap>=30 && cap<=240)
    {
        GEngine->SetMaxFPS(float(cap));
        Record+=FString::Printf(TEXT("Trial cap %d\n"),cap);
    }
    Fast=Option(TEXT("NoPhotos"));
    FParse::Value(FCommandLine::Get(),TEXT("District="),Index);
    Index=FMath::Clamp(Index,0,int(DistrictCount)-1);
}
FDispatchTest::~FDispatchTest()
{
    if(Bench)FPlatformMemory::UnmapNamedSharedMemoryRegion(Bench);
}
void FDispatchTest::Photo()
{
    if(!Fast)
    {
        FString pic=FString::Printf(TEXT("View%02d.png"),Shots);
        FScreenshotRequest::RequestScreenshot(Folder/pic,false,false,false);
    }
    ++Shots;
}
void FDispatchTest::Expect(bool condition,const FString& message)
{
    Record+=FString(condition?TEXT("PASS "):TEXT("FAIL "))+message+TEXT("\n");
    if(!condition)++Errors;
}
void FDispatchTest::Finish()
{
    Closed=true;
    Frames.Sort();
    if(Frames.Num()>30)Record+=FString::Printf(TEXT("realIntervalMedianMs=%.3f p95Ms=%.3f samples=%d p99Ms=%.3f peakMs=%.3f\n"),
        Frames[Frames.Num()/2],Frames[int(Frames.Num()*.95)],Frames.Num(),
        Frames[int(Frames.Num()*.99)],Frames.Last());
    Record+=FString::Printf(TEXT("elapsed=%.3f frames=%d views=%d failures=%d\n"),FPlatformTime::Seconds()-Time,Step,Shots,Errors);
    FFileHelper::SaveStringToFile(Record,*(Folder/TEXT("report.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
void FDispatchTest::Advance()
{
    if(Closed)return;
    // An offscreen Slate texture skips the desktop swap chain and its
    // previous-frame wait. Bound queued GPU work even while looking into a
    // wall or down at the pavement, where occlusion queries can disappear.
    // Only the unattended renderer needs this. The visible game already
    // gets this pacing at presentation. The render thread owns fence state.
    if(PreviousDraw)
    {
        ENQUEUE_RENDER_COMMAND(PaceDispatchTrial)(
            [fence=PreviousDraw,prior=DrawBegun](FRHICommandListImmediate& list)
            {
                if(prior)
                {
                    fence->Wait(list,list.GetGPUMask());
                    fence->Clear();
                }
                list.WriteGPUFence(fence.GetReference());
            });
        DrawBegun=true;
    }
    const double now=FPlatformTime::Seconds();
    if(Step>70 && G.Page==EPage::Playing) Frames.Add((now-Mark)*1000.);
    Mark=now;
#if WITH_EDITOR
    if(Option(TEXT("DispatchScenes")) || Option(TEXT("DispatchReel")))
    {
        if(Option(TEXT("DispatchScenes"))) ShotList();
        else Take();
        ++Step;
        return;
    }
    if(Option(TEXT("DispatchPortrait")))
    {
        // Capture the same original models and lighting used in the live kit screen.
        if(Step==15) { G.Act(EAction::Solo); G.Clean=true; }
        const int frame=Step-20;
        if(frame>=0)
        {
            int index=frame/12;
            if(index>=Players*DistrictCount)Finish();
            else if(frame%12==0) { G.PickMap(index/Players); G.Pick(index%Players); }
            else if(frame%12==8)Photo();
        }
        ++Step;
        return;
    }
#endif
    if(Option(TEXT("DispatchKeys")) || Option(TEXT("DispatchTransit")))
    {
        if(Option(TEXT("DispatchTransit")))Transit();
        else Keyboard();
        ++Step;
        return;
    }
    const auto pending=G.Controls.tap;
    G.Controls={};
    G.Controls.tap=pending;
    if(Option(TEXT("DispatchSquad")))Network();
    else if(Option(TEXT("DispatchAuto")))Endurance();
    else if(Option(TEXT("DispatchFalls")))Falls();
    else if(Option(TEXT("DispatchSights")))Sights();
    else Review();
    ++Step;
}
void FDispatchTest::Position()
{
    // Select two mutually visible pieces of walkable ground with enough
    // room in both directions, then use real movement, hit tests and input.
    auto& round=G.Local->state;
    G.Local->Attendance(63);
    auto& arena=*G.Owner.Site->Land;
    double best=1.e9;
    for(const auto& node:arena.walk.nodes)
    {
        if(node.island!=arena.walk.Largest || node.p.z<-.09 || node.p.z>.48 || Protected(arena,node.p,12.))continue;
        const double cost=(node.p-Block(round.map).pickups[0]).FlatSq();
        if(cost>=best)continue;
        for(int yaw=0;yaw<12;++yaw)
        {
            const double angle=yaw*Pi/6.;
            auto q=node.p+Direction(angle)*8.7;
            if(!arena.floor.CanStand(q) || Protected(arena,q,11.) || !arena.floor.Path(node.p,q)) continue;
            auto front=node.p+Up*1.52;
            if(!arena.scene.Clear(front,q+Up*1.42)||!arena.scene.Clear(front,q+Up*.78)) continue;
            StartSpot=node.p;Target=q;ViewYaw=angle;best=cost;break;
        }
    }
    Expect(best<1.e8,TEXT("Open firing lane in ")+FString(UTF8_TO_TCHAR(Block(round.map).name)));
    auto& me=round.men[G.Slot];
    auto& foe=round.men[G.Slot^1];
    me.pos=StartSpot;me.yaw=ViewYaw;me.pitch=-.049;
    foe.pos=Target;foe.yaw=Wrap(ViewYaw+Pi);foe.pitch=0.;
    G.Aim={me.yaw,me.pitch};
    me.protection=foe.protection=0.;
    round.phase=Active;round.clock=351.;
    round.bag=Block(round.map).pickups[1];
    round.parcel=1;
}
void FDispatchTest::Review()
{
    using A=EAction;
    auto& c=G.Controls;
    switch(Step)
    {
    case 31:Expect(G.Page==EPage::Front,TEXT("Main menu"));Photo();break;
    case 36:G.Act(A::Confirm);break;
    case 47:Expect(G.Page==EPage::Solo,TEXT("Bot team selector"));Photo();break;
    case 52:G.Act(A::Seat,2);G.Act(A::Map,1);break;
    case 68:Photo();break;
    case 73:G.Act(A::Map,2);G.Act(A::Seat,5);break;
    case 87:Photo();break;
    case 92:G.Act(A::Map,3);G.Act(A::Seat,0);break;
    case 108:Photo();break;
    case 113:G.Act(A::Map,4);G.Act(A::Seat,4);break;
    case 127:Photo();break;
    case 132:G.Act(A::Back);G.Act(A::Join);break;
    case 143:Photo();break;
    case 149:G.Act(A::Back);G.Act(A::Options);break;
    case 160:Photo();break;
    case 165:G.Act(A::Back);G.Act(A::Orders);break;
    case 176:Photo();break;
    case 182:G.Act(A::Back);G.Act(A::Private);G.Act(A::Seat,3);break;
    case 194:Photo();break;
    case 200:G.Act(A::Back);G.Act(A::Solo);G.Act(A::Map,0);G.Act(A::Seat,0);G.BeginRound(131u);break;
    case 224:Expect(G.Page==EPage::Playing&&G.Local&&G.Picture&&G.Picture->started,TEXT("Started round"));Photo();break;
    case 228:G.MapOpen=true;break;
    case 237:Photo();break;
    case 242:G.MapOpen=false;G.Roster=true;break;
    case 252:Photo();break;
    case 257:G.Roster=false;G.Act(A::Back);break;
    case 268:Expect(G.Page==EPage::Break,TEXT("Pause"));Photo();break;
    case 273:G.Act(A::Continue);Position();break;
    case 307:Photo();break;
    case 340:Expect(G.Local->state.men[G.Slot].steady,TEXT("Aim and steady"));Photo();break;
    case 350:c.tap|=MarkPress;break;
    case 362:Expect(G.Local->state.teams[0].ping.duration>0.,TEXT("Mark"));Photo();break;
    case 385:Expect(G.Stage->Impacts>0,TEXT("Shot reaches the opposing soldier"));Photo();break;
    case 397:Expect(!G.Local->state.men[1].Alive(),TEXT("Opposing soldier collapses"));c.tap|=LoadPress;break;
    case 435:Photo();break;
    case 476:c.tap|=NextKit;break;
    case 513:Expect(G.Local->state.men[0].kit==Secondary,TEXT("Wheel to pistol"));Photo();break;
    case 519:c.tap|=NextKit;break;
    case 558:Expect(G.Local->state.men[0].throwing,TEXT("Wheel to grenade and prime"));Photo();break;
    case 561:c.tap|=ReleaseThrow;break;
    case 594:c.tap|=ToggleLow;break;
    case 626:Expect(G.Local->state.men[0].Low(),TEXT("Crouch"));Photo();break;
    case 634:c.tap|=ToggleProne;break;
    case 676:Expect(G.Local->state.men[0].Down(),TEXT("Go prone"));Photo();break;
    case 691:c.tap|=ToggleProne;break;
    case 734:c.tap|=BringSmoke;break;
    case 768:Expect(G.Stage->Blasts>0,TEXT("Thrown grenade detonates"));Photo();break;
    case 785:c.tap|=BringPrimary;break;
    case 810:
    {
        auto& round=G.Local->state;
        round.charges[0]={round.men[0].pos+Up*.2,{},.185,1,true};
        break;
    }
    case 851:Expect(!G.Local->state.men[0].Alive()&&G.Stage->Severed>0,TEXT("Close blast and physical fall"));Photo();break;
    case 875:c.tap|=SpawnPress;break;
    case 919:Expect(G.Local->state.men[0].preferHome,TEXT("Home chosen during tap out"));Photo();break;
    case 1420:Expect(!G.Local->state.men[0].Alive()&&G.Local->state.men[0].knocked>2.92,TEXT("Ten seconds in the death view"));break;
    case 1490:Photo();break;
    case 1608:Expect(G.Local->state.men[0].Alive()&&G.Local->state.men[0].spawn==2,TEXT("Automatic return within three seconds"));Photo();break;
    case 1620:G.Local->state.clock=.14;G.Local->state.teams[0].score=1;break;
    case 1646:Expect(G.Page==EPage::Finished,TEXT("End panel on victory"));Photo();break;
    case 1652:G.Act(A::Rematch);break;
    case 1670:Expect(G.Page==EPage::Solo,TEXT("Back to team selection"));Photo();break;
    case 1680:Finish();break;
    }
    if(Step>=312&&Step<=393)c.held|=AimIn|Sprint;
    if(Step>=365&&Step<=387)c.held|=HoldTrigger;
    if(Step>=540&&Step<561)c.held|=HoldTrigger;
}
void FDispatchTest::Sights()
{
    const int shot=(Step-30)/264,k=(Step-30)%264;
    if(Step<30)return;
    if(shot>=Players){Finish();return;}
    auto& c=G.Controls;
    if(k==0)
    {
        G.Front();G.Act(EAction::Solo);
        G.PickMap(shot%DistrictCount);G.Pick(shot);G.BeginRound(73u);
    }
    if(k==10)Position();
    if(k>=34 && k<86)c.held|=AimIn|Sprint;
    if(k==88)c.tap|=BringSidearm;
    if(k>=115 && k<162)c.held|=AimIn;
    if(k==165)c.tap|=BringFrag;
    if(k>=192 && k<233)c.held|=shot%3==1?ShortLob:HoldTrigger;
    if(k==233)c.tap|=ReleaseThrow;
    if(k==239)
    {
        const auto& p=G.Local->state.men[shot];
        Expect(p.Releasing() && p.underhand==(shot%3==1) && p.lastShot>1.,TEXT("Throw and recover without cycling rifle"));
    }
    if(k==32 || k==71 || k==113 || k==155 || k==189 || k==228 || k==239 || k==246)Photo();
}
// Offline presentation drill. Freeze the other five soldiers and compare
// the same patch of ground with and without blasts and smoke. Each view
// includes a complete fall, ground hold and automatic return.
void FDispatchTest::Falls()
{
    if(Step<13)return;
    if(Step==13)
    {
        G.PickMap(Index);G.Pick(0);
        G.BeginRound(823199u+Index);
        Position();
        return;
    }
    auto& round=G.Local->state;
    auto& me=round.men[G.Slot];
    const auto& stage=*G.Stage;
    if(G.ElapsedMatch>130.||FPlatformTime::Seconds()-Time>226.||G.Page!=EPage::Playing ||
        stage.Eye.ContainsNaN() || stage.Angle.ContainsNaN() || stage.Eye.SizeSquared()>1.0e9)
    {
        Expect(false,TEXT("Fall camera left the test area or the round stalled"));
        Finish();return;
    }
    if(Life!=me.spawn)
    {
        if(Life>=1)
        {
            // At 30 Hz, two simulation ticks can land in one displayed frame.
            // Keep the comparison in whole match ticks. Converting 652 ticks
            // to seconds and subtracting 13 rounds above the 40 ms boundary.
            const int ageTicks=int(round.tick-uint32(Wait));
            constexpr int scheduled=int((DownTime+ReturnTime)*TickRate+.5);
            Record+=FString::Printf(TEXT("Return life=%d observedTicks=%d scheduledTicks=%d\n"),Life,ageTicks,scheduled);
            Expect(Phase==2 && FMath::Abs(ageTicks-scheduled)<=2,
                TEXT("Fall held until reinforcement"));
            ReportClock(TEXT("casualty"),Combat);
            Combat=FIntervals{};
            if(Life>=8)
            {
                Expect(stage.Blasts==4 && stage.Severed>=4,TEXT("Four point-blank detonations"));
                Finish();return;
            }
        }
        Life=me.spawn;
        Wait=int(round.tick);Phase=0;Tick=0;
        me.pos=StartSpot;
        G.Aim={Wrap(ViewYaw+Pi*.25*(Life-1)),-.028};
        me.yaw=G.Aim.yaw;
        me.protection=0.;
        for(auto& cloud:round.clouds)cloud={};
        if((Life-1)&2)round.clouds[0]={StartSpot,13.};
    }
    if(Phase==0 && int(round.tick)-Wait>=48)
    {
        Phase=1;
        if(!(Life&1))round.charges[0]={me.pos+Up*.18,{},.08,1,true};
        else
        {
            // A control fall adds no marks or blast effects.
            me.hp=0;me.knocked=DownTime+ReturnTime;
        }
    }
    if(Phase==1 && !me.Alive())
    {
        Phase=2;Wait=int(round.tick);
        Record+=FString::Printf(TEXT("Life %d burst=%d smoke=%d\n"),Life,int(!(Life&1)),int(((Life-1)&2)!=0));
    }
    if(Phase==2 && PreviousFrame>0.)
    {
        const double frame=(Mark-PreviousFrame)*1000.;
        const double work=FMath::Clamp((G.LastFrame-PreviousFrame)*1000.,0.,frame);
        const auto age=round.tick-uint32(Wait);
        if((Tick<26 && age>=26)||(Tick<194 && age>=194))Photo();
        Tick=age;
        Combat.Wall.Add(frame);
        Combat.GameMax=FMath::Max(Combat.GameMax,work);
        if(frame>Combat.PeakFrame){Combat.PeakFrame=frame;Combat.WorstFrameAt=age;}
        if(frame>80. && ++Combat.LongFrames<=6)
            Record+=FString::Printf(TEXT("Interval age=%u total=%.1fms game=%.1fms position=%s view=%s\n"),
                age,frame,work,*stage.Eye.ToString(),*stage.Angle.ToString());
    }
    PreviousFrame=Mark;
}
void FDispatchTest::Endurance()
{
    if(Step<13)return;
    if(Step==13)
    {
        G.PickMap(Index);G.Pick(Index%Players);
        G.BeginRound(19041u+Index);
        G.Local->Attendance(0);
        return;
    }
    const auto& p=G.Local->state.men[G.Slot];
    G.Aim={p.yaw,p.pitch};
    if(Step==95||Step==382||(Step>900 && Step%1579==0))Photo();
    // A high-refresh client can render 70,000 frames before the round ends.
    // Bound both clocks independently, including when simulation stalls.
    if(G.Page==EPage::Finished||G.ElapsedMatch>527.||FPlatformTime::Seconds()-Time>620.)
    {
        const auto& state=G.Local->state;
        Record+=FString::Printf(TEXT("District %d clock %.2f score %d-%d shots %d impacts %d losses %d blasts %d breaks %d\n"),
            G.Map,G.ElapsedMatch,state.teams[0].score,state.teams[1].score,G.Stage->Bullets,G.Stage->Impacts,G.Stage->Drops,G.Stage->Blasts,G.Stage->Severed);
        Expect(G.Page==EPage::Finished&&state.phase==Victory,TEXT("Full round reached the end screen"));
        Expect(G.Stage->Drops>0&&G.Stage->Impacts>0&&G.Stage->Bullets>0,TEXT("Live firing, hits and falls"));
        Expect(state.teams[0].score+state.teams[1].score>0,TEXT("Teams recovered and returned a satchel"));
        Finish();
    }
}
}
