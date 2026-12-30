#pragma once
#include "CoreMinimal.h"
#include "Desk/FieldLink.h"
#include "UObject/StrongObjectPtr.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

class IVoiceCapture;
class UAudioComponent;
class USoundWaveProcedural;

namespace Dispatch
{
class FSquadVoice
{
public:
    void Tick(UObject* Context,FFieldLink& Room,bool KeyDown);
    void End();
    void ToggleMute();
    bool Speaking(int Seat) const {return FPlatformTime::Seconds()-LastWord[Seat]<.26;}
    bool Muted=false,Talking=false,NoMic=false;
    int Played=0,Captured=0,Queued=0;
    float Volume=1.f,Level=0.f;
private:
    friend class FDispatchTest;
    TSharedPtr<IVoiceCapture> Device;
    TStrongObjectPtr<USoundWaveProcedural> Lines[Volga::Play::Players];
    TStrongObjectPtr<UAudioComponent> Speakers[Volga::Play::Players];
    double LastWord[Volga::Play::Players]{};
    TArray<uint8> Samples;
    Volga::Play::Radio::Audio Buffer{};
    int Fill=0;
    void Transmit(FFieldLink& Room);
    void Receive(UObject* Context,const FSoundByte& Block);
    void Release();
};
}
