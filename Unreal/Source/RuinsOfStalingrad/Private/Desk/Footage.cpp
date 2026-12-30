#include "Desk/DispatchTest.h"
#if WITH_EDITOR
#include "AudioMixerBlueprintLibrary.h"
#include "Desk/FieldScene.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;

// Find interesting beats in seeded, unmodified bot matches. Only an offline
// editor can read this timeline. No private match state or voice is involved.
void FDispatchTest::ShotList()
{
    if(Step<15)return;
    const int map=Step-15;
    if(map>=DistrictCount){Finish();return;}
    G.Front();G.PickMap(map);G.Pick(1);
    G.BeginRound(24003u);
    G.Local->Attendance(0);
    FString rows=TEXT("district,seed,tick,event,source,target,detail,x,y,z,distance,score0,score1\n");
    for(int take=0;take<9;++take)
    {
        const unsigned seed=24003u+79817u*take;
        auto& match=*G.Local;
        match.Begin(seed,0);
        while(match.state.phase!=Victory && match.state.tick<26600)
        {
            match.Advance({});
            const auto& s=match.state;
            for(const auto& e:match.events)
            {
                const TCHAR* what=nullptr;
                switch(e.what)
                {
                case Kind::Thrown:what=TEXT("Throw");break;
                case Kind::Hit:what=TEXT("Hit");break;
                case Kind::Knockout:what=TEXT("Fall");break;
                case Kind::Explosion:what=TEXT("Blast");break;
                case Kind::RelayBuilt:what=TEXT("Relay");break;
                case Kind::RelayLost:what=TEXT("Broke");break;
                case Kind::SupportCalled:what=TEXT("Order");break;
                case Kind::Smoke:what=TEXT("Smoke");break;
                case Kind::Pack:what=TEXT("Pickup");break;
                case Kind::Filed:what=TEXT("Score");break;
                case Kind::Mark:what=TEXT("Mark");break;
                case Kind::Clamber:what=TEXT("Climb");break;
                default:break;
                }
                if(!what)continue;
                double distance=0.;
                if(e.from>=0 && e.from<Players)distance=(s.men[e.from].pos-e.spot).Length();
                rows+=FString::Printf(TEXT("%d,%u,%u,%s,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%d,%d\n"),
                    map,seed,s.tick,what,e.from,e.to,e.detail,e.spot.x,e.spot.y,e.spot.z,distance,s.teams[0].score,s.teams[1].score);
            }
        }
    }
    Expect(FFileHelper::SaveStringToFile(rows,*(Folder/FString::Printf(TEXT("Map%d.csv"),map)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Local scene list"));
    G.Front();
}

void FDispatchTest::Take()
{
    if(Step<20)return;
    if(Step==20)
    {
        FString recipe;
        FParse::Value(FCommandLine::Get(),TEXT("Reels="),recipe);
        TArray<FString> parts;
        recipe.ParseIntoArray(parts,TEXT("_"),true);
        int count=0;
        for(const FString& row:parts)
        {
            TArray<FString> values;
            row.ParseIntoArray(values,TEXT("-"),false);
            if(values.Num()!=6){Expect(false,TEXT("Expected district, seat, seed, tick, frames and HUD"));Finish();return;}
            FTake item{FCString::Atoi(*values[0]),FCString::Atoi(*values[1]),FCString::Atoi(*values[2]),
                FCString::Atoi(*values[3]),FCString::Atoi(*values[4]),FCString::Atoi(*values[5])};
            if(item.District<0 || item.District>=DistrictCount || item.Seat<0 || item.Seat>=Players ||
               item.Start<0 || item.Start>25999 || item.Seed<0 || item.Frames<1 || item.Frames>1800 ||
               item.Show<0 || item.Show>1){Expect(false,TEXT("Invalid cut"));Finish();return;}
            Takes.Add(item);
            count+=item.Frames+60;
        }
        if(Takes.IsEmpty()||count>5200){Expect(false,TEXT("Check footage length"));Finish();return;}
        FString cameras;
        FParse::Value(FCommandLine::Get(),TEXT("CameraTracks="),cameras);
        parts.Reset();
        cameras.ParseIntoArray(parts,TEXT("_"),true);
        for(const auto& track:parts)
        {
            TArray<FString> v;
            track.ParseIntoArray(v,TEXT(":"),false);
            if(v.Num()!=14){Expect(false,TEXT("Expected cut, FOV and four XYZ points"));Finish();return;}
            const int index=FCString::Atoi(*v[0]);
            if(!Takes.IsValidIndex(index)||Takes[index].Seed==0||Takes[index].Show)
            {
                Expect(false,TEXT("Camera tracks require a clean offline take"));Finish();return;
            }
            auto& rail=Takes[index];
            rail.Lens=FMath::Clamp(FCString::Atof(*v[1]),23.f,110.f);
            auto position=[&](int i){return FVector(FCString::Atod(*v[i]),FCString::Atod(*v[i+1]),FCString::Atod(*v[i+2]));};
            rail.From=position(2);rail.To=position(5);
            rail.Subject=position(8);rail.EndSubject=position(11);
        }
        IFileManager::Get().MakeDirectory(*(Folder/TEXT("Reel")),true);
        Saving=!FParse::Param(FCommandLine::Get(),TEXT("Contact"));
        if(Saving) UAudioMixerBlueprintLibrary::StartRecordingOutput(&G.Owner,count/30.f+2.f);
        Frame=0;
    }
    if(Cut>=Takes.Num())
    {
        if(Frame==0 && Saving)UAudioMixerBlueprintLibrary::StopRecordingOutput(
            &G.Owner,EAudioRecordingExportType::WavFile,TEXT("Dispatch"),TEXT(""));
        if(++Frame>=76 || !Saving)Finish();
        return;
    }
    const auto& take=Takes[Cut];
    if(Frame==0)
    {
        if(Cut)G.Front();
        G.PickMap(take.District);
        G.Pick(take.Seat);
        if(take.Seed>0)
        {
            G.BeginRound(take.Seed);
            G.Local->Attendance(0);
            const int pre=FMath::Max(take.Start-100,0);
            for(int k=0;k<pre;++k)G.Local->Advance({});
            G.Picture->Intake(G.Local->state,0);
        }
        else G.Act(EAction::Solo);
        G.Clean=!take.Show;
    }
    if(take.Seed>0)
    {
        const auto& person=G.Local->state.men[G.Slot];
        G.Aim={person.yaw,person.pitch};
        if(take.Lens>0.f)
        {
            const double t=FMath::Clamp((Frame-60.)/FMath::Max(1,take.Frames-1),0.,1.);
            const FVector eye=FMath::Lerp(take.From,take.To,t);
            const FVector target=FMath::Lerp(take.Subject,take.EndSubject,t);
            G.Stage->RailFOV=take.Lens;
            G.Stage->RailEye=eye*100.;
            G.Stage->RailAngle=(target-eye).Rotation();
        }
    }
    if(Frame==60)
        Record+=FString::Printf(TEXT("cut %d at %d frames %d audio %d district %d seat %d tick %u\n"),Cut,
            OutputFrame,take.Frames,Step-20,take.District,take.Seat,take.Seed?G.Local->state.tick:0);
    if(Frame>=60)
    {
        if(Saving || (Frame-60)%10==0)
        {
            const FString file=FString::Printf(TEXT("Reel/Frame-%04d.png"),Shots++);
            FScreenshotRequest::RequestScreenshot(Folder/file,false,false,false);
        }
        ++OutputFrame;
    }
    if(++Frame>=take.Frames+60)
    {
        ++Cut;
        Frame=0;
    }
}
}
#endif
