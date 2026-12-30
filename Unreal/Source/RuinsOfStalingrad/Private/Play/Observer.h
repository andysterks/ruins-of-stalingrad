#pragma once
#include "Play/Wire.h"
#include <deque>

namespace Volga::Play
{
// A display clock for remote actors and a separate command history for our
// own body. HP, inventory, scoring and all wound events come from the host.
class Observer
{
public:
    explicit Observer(const Arena& level,int player,bool remote);
    const Arena& field;
    int slot;
    bool online,started=false;
    uint32_t serial=0,seen=0,acknowledged=0;
    Round authority,display;
    double correction=0.,maxCorrection=0.,clock=0.;
    void Intake(const Round& state,uint32_t ack);
    bool Command(Input& action);
    void Show(double dt,double partial,Angles view);
    int Queued() const {return int(pending.size());}
private:
    std::deque<Input> pending;
    std::deque<Round> received;
    Man current,before;
    Vec residual;
    uint32_t predictionTick=0;
    bool Predict(const Input& action);
};
Man Transition(const Man& from,const Man& to,double t);
}
