#include "Play/Match.h"
#include "Play/Radio.h"
#include "Play/Wire.h"
#include <iostream>
using namespace Volga;
using namespace Volga::Play;
int Protocol()
{
    int failures=0,sent=0;
    size_t bytes=0,peak=0;
    auto check=[&](bool ok){if(!ok)++failures;};
    Input src{8192,732,2.727,-.446,-.71,1.,uint16_t(LeanRight|Sprint),uint16_t(FirePress|ToggleLow)};
    Wire::Writer wire;
    Wire::Encode(wire,src);
    Input result;
    check(wire.data.size()==Wire::InputSize);
    check(Wire::Decode(wire.data,result));
    check(result.held==src.held && result.tap==src.tap && result.seen==src.seen &&
        std::abs(result.forward-src.forward)<.0042 && std::abs(result.pitch-src.pitch)<.0001);
    wire.data.pop_back();check(!Wire::Decode(wire.data,result));
    Works w;w.Build(Tenements);
    Arena level;level.Build(w);
    Match game(level);game.Begin(72,0,.52);
    Events events;
    for(int i=0;i<7500 && game.state.phase!=Victory;++i)
    {
        game.Advance({});
        events.insert(events.end(),game.events.begin(),game.events.end());
        if(i%2==0)continue;
        Wire::Writer out;
        Wire::Encode(out,game.state,{1,26,4,11,74,4},events);
        ++sent;
        peak=std::max(peak,out.data.size());
        bytes+=out.data.size();
        Wire::Message copy;
        check(Wire::Decode(out.data,copy));
        check(copy.ack[4]==74 && copy.round.tick==game.state.tick && copy.effects.size()==events.size());
        for(int j=0;j<6;++j)
        {
            const auto& p=copy.round.men[j];const auto& s=game.state.men[j];
            check(p.fireGrace==s.fireGrace && p.loadGrace==s.loadGrace);
            check(p.spawn==s.spawn && p.hp==s.hp && (p.pos-s.pos).Sq()<.000021 && (p.Eye()-s.Eye()).Length()<.009);
        }
        for(size_t j=0;j<events.size();++j)
            check(copy.effects[j].what==events[j].what && copy.effects[j].extra==events[j].extra);
        events.clear();
        out.data.pop_back();
        check(!Wire::Decode(out.data,copy));
    }
    Radio::Audio speech{},decoded{};
    double square=0.,error=0.;
    for(int i=0;i<Radio::Samples;++i)
        speech[i]=int16_t(std::sin(i*.15)*13863.+std::cos(i*.772)*3366.);
    auto sound=Radio::Encode(speech);
    check(Radio::Decode(sound,decoded));
    for(int i=0;i<Radio::Samples;++i)
    {
        square+=Square(speech[i]);error+=Square(decoded[i]-speech[i]);
    }
    check(error<square*.024);
    sound[2]=156;
    check(!Radio::Decode(sound,decoded));
    std::cout<<"packets="<<sent<<" mean="<<bytes/sent<<" peak="<<peak<<" estimated B/s="<<bytes*25/sent
        <<" radio SNR="<<10.*std::log10(square/error)<<" dB failures="<<failures<<"\n";
    return failures?1:0;
}
