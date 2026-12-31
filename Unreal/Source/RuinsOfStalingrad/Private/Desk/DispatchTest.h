#pragma once
#include "Desk/DispatchGame.h"
#include "RHIResources.h"

namespace Dispatch
{
// Unattended QA lives outside normal input handling. These routines never
// intercept a player's keys, capture the microphone or edit an online state.
class FDispatchTest
{
public:
    explicit FDispatchTest(FGame& game);
    ~FDispatchTest();
    static void Start(FGame& game);
    void Advance();
private:
    FGame& G;
    FGPUFenceRHIRef PreviousDraw;
    bool DrawBegun=false;
    int Step=0,Shots=0,Errors=0,Wait=0;
    bool Fast=false,Closed=false;
    double Mark=0.,Time=0.;
    TArray<double> Frames;
    FString Folder,Record;
    void Photo();
    void Expect(bool condition,const FString& description);
    void Finish();
    void Review();
    void Keyboard();
    void Transit();
    void StanceKeys();
    int StanceStep=0;
    void Position();
    void Sights();
    void Endurance();
    void Falls();
    void Network();
    void Tone();
#if WITH_EDITOR
    struct FTake
    {
        int32 District=0,Seat=0,Seed=0,Start=0,Frames=0,Show=0;
        float Lens=0.f;
        FVector From{},To{},Subject{},EndSubject{};
    };
    TArray<FTake> Takes;
    int Cut=0,Frame=-1,OutputFrame=0;
    bool Saving=false;
    void ShotList();
    void Take();
#endif
    // Full-match peers steer only via normal controller commands.
    bool CompleteRound=false,CheckMixer=false;
    Volga::Play::Brain Pilot;
    double NextOrder=0.;
    int Life=-1;
    TArray<double> Pings;
    void PlayRound();
    FPlatformMemory::FSharedMemoryRegion* Bench=nullptr;
    int Peer=-1,Seats=0,Phase=0,Voices=0,Heard=0,Pulses=0,Motion=0,Clips=0;
    uint32 Tick=0;
    bool Transferred=false,Relieved=false,Called=false;
    double PhaseStart=0.,LastRadio=0.,MaxGap=0.,Latency=0.;
    // Separate the countdown from live control. Receiving a burst of snapshots
    // need not mean a pause in rendering, so measure both clocks.
    struct FIntervals
    {
        TArray<double> Wall;
        double PeakStep=0.,PeakFrame=0.,GameMax=0.;
        uint32 WorstStepAt=0,WorstFrameAt=0;
        int Skipped=0,LongFrames=0;
    };
    FIntervals Countdown,Combat;
    double PreviousFrame=0.;
    int PreviousSkips=0;
    void ObserveClock(double Now);
    void ReportClock(const TCHAR* Name,FIntervals& Intervals);
    Volga::Play::Travel Track;
    int Waypoint=0;
    void March();
    void SupportDrill();
    void CheckHouses();
    void Proof();
    int Index=0;
    Volga::Vec StartSpot,Target;
    double ViewYaw=0.;
};
}
