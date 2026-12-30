#include "Desk/DispatchTest.h"
#include "Interfaces/VoiceCapture.h"
#include "Misc/App.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
namespace
{
// Feed the real voice pipeline two uneven capture reads followed by a
// partial third read. Releasing the key must discard that partial block.
class FSignalSource final:public IVoiceCapture
{
    bool On=false;
    Radio::Audio Words{};
    int Chunk=0;
public:
    FSignalSource(int seat,int frame)
    {
        for(int j=0;j<Radio::Samples;++j)
            Words[j]=int16(1123.*std::sin((j+frame*Radio::Samples)*Pi*2.*(320+seat*50)/Radio::Rate));
    }
    bool Init(const FString&,int32 rate,int32 channels)override{return rate==Radio::Rate && channels==1;}
    void Shutdown()override{Stop();}
    bool Start()override{On=true;return true;}
    void Stop()override{On=false;}
    bool ChangeDevice(const FString&,int32,int32)override{return false;}
    bool IsCapturing()override{return On;}
    EVoiceCaptureState::Type GetCaptureState(uint32& available) const override
    {
        available=On?uint32(Chunk==1?sizeof(Words)-224:224):0;
        return On?EVoiceCaptureState::Ok:EVoiceCaptureState::NotCapturing;
    }
    EVoiceCaptureState::Type GetVoiceData(uint8* dst,uint32 size,uint32& n)override
    {
        const auto state=GetCaptureState(n);
        if(n>size)return EVoiceCaptureState::Error;
        if(n)FMemory::Memcpy(dst,reinterpret_cast<const uint8*>(Words.data())+(Chunk==1?224:0),n);
        ++Chunk;
        return state;
    }
    int32 GetBufferSize() const override{return sizeof(Words);}
    void DumpState() const override{}
};
}
void FDispatchTest::Tone()
{
    if(!FApp::IsUnattended() || !Bench || !G.Online)return;
    auto& radio=G.Radio;
    const auto source=MakeShared<FSignalSource>(G.Slot,Voices);
    radio.Device=source;
    radio.Talking=source->Start();
    for(int i=0;i<3;++i)radio.Tick(&G.Owner,*G.Online,true);
    const bool partial=radio.Fill==112;
    radio.Tick(&G.Owner,*G.Online,false);
    if(!partial || source->IsCapturing() || radio.Fill!=0)
        Expect(false,TEXT("Radio kept a partial block after releasing push to talk"));
}
}
