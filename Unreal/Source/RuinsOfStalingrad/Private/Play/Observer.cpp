#include "Play/Observer.h"

namespace Volga::Play
{
namespace
{
double Mix(double a,double b,double t){return a+(b-a)*t;}
Vec Mix(Vec a,Vec b,double t){return a+(b-a)*t;}
}
Man Transition(const Man& from,const Man& to,double t)
{
    if(from.spawn!=to.spawn || !from.Alive() || !to.Alive())return to;
    auto p=to;
    p.pos=Mix(from.pos,to.pos,t);
    p.velocity=Mix(from.velocity,to.velocity,t);
    p.yaw=from.yaw+Wrap(to.yaw-from.yaw)*t;
    p.pitch=Mix(from.pitch,to.pitch,t);
    p.stride=from.stride+Wrap(to.stride-from.stride)*t;
    p.height=Mix(from.height,to.height,t);
    p.lean=Mix(from.lean,to.lean,t);
    p.leanRoom=Mix(from.leanRoom,to.leanRoom,t);
    p.nose=Mix(from.nose,to.nose,t);
    p.aim=Mix(from.aim,to.aim,t);
    p.arm=Mix(from.arm,to.arm,t);
    p.pitchKick=Mix(from.pitchKick,to.pitchKick,t);
    p.yawKick=Mix(from.yawKick,to.yawKick,t);
    return p;
}
Observer::Observer(const Arena& level,int player,bool remote):field(level),slot(player),online(remote) {}
void Observer::Intake(const Round& state,uint32_t ack)
{
    if(started && state.tick<=authority.tick)return;
    const auto& mine=state.men[slot];
    const bool reset=!started || mine.spawn!=current.spawn || current.Alive()!=mine.Alive() || !state.Live();
    const Vec prior=current.pos;
    if(reset)pending.clear();
    while(!pending.empty() && pending.front().serial<=ack)pending.pop_front();
    acknowledged=ack;
    authority=state;
    predictionTick=state.tick;
    if(online)
    {
        before=current=mine;
        for(const auto& cmd:pending)Predict(cmd);
        if(!reset)
        {
            correction=(prior-current.pos).Length();
            maxCorrection=std::max(maxCorrection,correction);
            residual+=prior-current.pos;
            if(residual.Sq()>Square(.337)) residual={};
        }
        else residual={};
    }
    if(!started)
    {
        display=state;
        clock=state.tick;
        seen=state.tick;
    }
    received.push_back(state);
    while(received.size()>12)received.pop_front();
    started=true;
}
bool Observer::Predict(const Input& action)
{
    ++predictionTick;
    before=current;
    if(!current.Alive()||!authority.Live())return false;
    auto& p=current;
    Prepare(p,slot,action);
    Locomotion(p,slot,field,action,authority.carrier==slot);
    const bool atHome=(p.pos-field.Info().Home(Team(slot))).FlatSq()<Square(HomeRadius);
    if(atHome)
    {
        p.throwing=false;p.arm=0.;p.fireGrace=0;
        return false;
    }
    if(p.kit==Bomb && p.throwing && (action.Press(ReleaseThrow)||!action.Down(ShortLob|HoldTrigger)))
    {
        p.throwing=false;
        p.arm=ThrowFollow;p.lastShot=9.;p.fireGrace=0;
        --p.ammo[Bomb];
        p.change=.54;p.cooldown=.71;
        p.kit=Primary;
        return false;
    }
    if(!PeekShot(p,slot,action))return false;
    Kick(p,slot,predictionTick);
    return true;
}
bool Observer::Command(Input& action)
{
    action.serial=++serial;
    action.seen=online?seen:0;
    if(!online || !started || !authority.Live() || !authority.men[slot].Alive())return false;
    if(pending.size()>=16)return false;
    pending.push_back(action);
    return Predict(action);
}
void Observer::Show(double dt,double partial,Angles view)
{
    if(!started)return;
    const double last=authority.tick;
    if(online)
    {
        // Leave one snapshot plus jitter slack. A gentle rate correction
        // avoids a two-tick jump each time the next 25 Hz sample arrives.
        const double ideal=last-2.1;
        const double rate=Clamp(1.+.07*(ideal-clock),.79,1.24);
        clock=Clamp(clock+dt*TickRate*rate,std::max(double(received.front().tick),last-7.),last);
        if(!authority.Live())clock=last;
    }
    else clock=std::max(0.,last-1.+Clamp(partial));
    seen=uint32_t(std::lround(clock));
    while(received.size()>=3 && received[1].tick<=clock) received.pop_front();
    const auto& a=received.front();
    const auto& b=received.size()>1?received[1]:a;
    const double t=a.tick==b.tick?1.:Clamp((clock-a.tick)/(b.tick-a.tick));
    display=authority;
    for(int i=0;i<Players;++i)
    {
        const auto& latest=authority.men[i];
        if(!latest.Alive() || latest.spawn!=a.men[i].spawn)continue;
        if(i==slot && online)
        {
            auto p=Transition(before,current,Clamp(partial));
            residual=residual*std::exp(-dt*21.);
            Vec candidate=p.pos+residual;
            // Corrections can never carry the eye through an obstruction.
            if(residual.Sq()>.000001 && field.floor.Room(candidate,StairRise).fits(candidate.z,p.height))p.pos=candidate;
            display.men[i]=p;
        }
        else display.men[i]=Transition(a.men[i],b.men[i],t);
    }
    for(int i=0;i<Packets;++i)
    {
        const auto& x=a.charges[i];const auto& y=b.charges[i];
        auto& shown=display.charges[i];
        if(shown.time>0. && x.time>0. && y.time>0. && y.time<=x.time && shown.time<=y.time &&
           x.owner==y.owner && y.owner==shown.owner)
        {
            shown.pos=Mix(x.pos,y.pos,t);
            shown.time=Mix(x.time,y.time,t);
        }
    }
    if(display.men[slot].Alive())
    {
        display.men[slot].yaw=view.yaw;
        display.men[slot].pitch=view.pitch;
    }
}
}
