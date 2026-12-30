#include "Desk/SquadVoice.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "VoiceModule.h"
#include "Misc/App.h"
#include "Interfaces/VoiceCapture.h"

namespace Dispatch
{
using namespace Volga::Play;

void FSquadVoice::Release()
{
    Talking=false;
    if(!Samples.IsEmpty())FMemory::Memzero(Samples.GetData(),Samples.Num());
    if(Device)
    {
        Device->Stop();
        Device.Reset();
    }
    Fill=0;
    Level=0.f;
    Buffer.fill(0);
    Samples.Reset();
}
void FSquadVoice::End()
{
    Release();
    NoMic=false;
    for(int i=0;i<Players;++i)
    {
        if(Speakers[i].IsValid())
        {
            Speakers[i]->Stop();
            Speakers[i]->DestroyComponent();
            Speakers[i].Reset();
        }
        Lines[i].Reset();
        LastWord[i]=0.;
    }
}
void FSquadVoice::ToggleMute()
{
    Muted=!Muted;
    if(Muted) End();
}
void FSquadVoice::Transmit(FFieldLink& Room)
{
    if(NoMic)return;
    if(!Device)
    {
        // Automated playtests can inject a deterministic input, never a real device.
        if(FApp::IsUnattended())return;
        Device=FVoiceModule::Get().CreateVoiceCapture(FString(),Radio::Rate,1);
        if(!Device || !Device->Start())
        {
            Release();
            NoMic=true;
            return;
        }
        Talking=true;
    }
    uint32 Available=0,Read=0;
    const auto State=Device->GetCaptureState(Available);
    if(State==EVoiceCaptureState::Error || State==EVoiceCaptureState::UnInitialized)
    {
        Release();
        NoMic=true;
        return;
    }
    if(State!=EVoiceCaptureState::Ok || Available<2 || Available>131072)return;
    Samples.SetNumUninitialized(int32(Available),EAllowShrinking::No);
    if(Device->GetVoiceData(Samples.GetData(),Available,Read)!=EVoiceCaptureState::Ok || Read>Available)
    {
        FMemory::Memzero(Samples.GetData(),Samples.Num());
        return;
    }
    // Keep the last 140 ms after a stall. Never transmit old speech on the next press.
    const int32 Total=int32(Read/2);
    for(int32 i=FMath::Max(0,Total-7*Radio::Samples);i<Total;++i)
    {
        int16 Value;
        FMemory::Memcpy(&Value,Samples.GetData()+2*i,sizeof(Value));
        Buffer[Fill++]=Value;
        Level=FMath::Max(Level,FMath::Abs(int32(Value))*(1.f/14300.f));
        if(Fill==Radio::Samples)
        {
            Room.Send(Radio::Encode(Buffer));
            ++Captured;
            Fill=0;
        }
    }
    FMemory::Memzero(Samples.GetData(),Samples.Num());
}
void FSquadVoice::Receive(UObject* Context,const FSoundByte& Block)
{
    Radio::Audio Words;
    if(!Radio::Decode(Block.Data,Words))return;
    const int i=Block.Slot;
    const double Clock=FPlatformTime::Seconds();
    auto& Wave=Lines[i];
    auto& Speaker=Speakers[i];
    if(!Wave.IsValid())
    {
        Wave.Reset(NewObject<USoundWaveProcedural>(Context));
        Wave->SetSampleRate(Radio::Rate);
        Wave->NumChannels=1;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Wave->SoundGroup=SOUNDGROUP_Voice;
        Wave->bLooping=false;
        Wave->Priority=6.f;
        Speaker.Reset(UGameplayStatics::CreateSound2D(Context,Wave.Get(),Volume,1.f,0.f,nullptr,false,false));
    }
    const bool WasSilent=Clock-LastWord[i]>.377;
    LastWord[i]=Clock;
    ++Played;
    if(!Speaker.IsValid())return;
    if(WasSilent || Wave->GetAvailableAudioByteCount()>Radio::Samples*2*10)
    {
        Wave->ResetAudio();
        const Radio::Audio Quiet{};
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Quiet.data()),sizeof(Quiet));
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Quiet.data()),sizeof(Quiet));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Words.data()),sizeof(Words));
    Speaker->SetVolumeMultiplier(Volume);
    if(!Speaker->IsPlaying()) Speaker->Play();
    if(Speaker->IsPlaying())++Queued;
}
void FSquadVoice::Tick(UObject* Context,FFieldLink& Room,bool KeyDown)
{
    Level*=.853f;
    if(!KeyDown || Muted || !Room.Ready())
    {
        if(Talking||Device)Release();
        NoMic=false;
    }
    else Transmit(Room);
    if(!Muted && Room.Ready())
        for(const auto& Line:Room.Speech)
            if(Room.Room.Human(Line.Slot) && Volga::Play::Team(Room.Room.Own)==Volga::Play::Team(Line.Slot) &&
               Room.Room.Own!=Line.Slot) Receive(Context,Line);
    Room.Speech.Reset();
    for(int i=0;i<Players;++i)
    {
        if(!Speakers[i].IsValid()||!Speakers[i]->IsPlaying())continue;
        if(!Room.Room.Human(i) || Room.Room.Own==i || Team(i)!=Team(Room.Room.Own) ||
           FPlatformTime::Seconds()-LastWord[i]>.819)
        {
            Speakers[i]->Stop();
            if(Lines[i].IsValid()) Lines[i]->ResetAudio();
            LastWord[i]=0.;
        }
    }
}
}
