#include "Play/Match.h"
#include "Play/Observer.h"
#include <iostream>

using namespace Volga;
using namespace Volga::Play;
namespace
{
struct Mail { int due; Wire::Message contents; };
struct Action { int due; Input cmd; };
bool SimulateView(const Arena& field,int hz,int delay,int loss)
{
    Match sim(field);
    sim.Begin(49,63,0.);
    Observer eye(field,0,true);
    eye.Intake(sim.state,0);
    std::deque<Action> uplink;
    std::deque<Mail> stream;
    Random jitter{3945};
    Orders orders{};
    uint32_t ack=0;
    int arrivals=0,drops=0,maxPending=0,mismatch=0;
    std::vector<double> misses;
    Vec previous=sim.state.men[0].pos;
    double maxShift=0.;
    bool crouch=false,prone=false;
    double remainder=0.;
    for(int frame=0;frame<hz*16;++frame)
    {
        while(!stream.empty() && stream.front().due<=frame)
        {
            auto& msg=stream.front().contents;
            eye.Intake(msg.round,msg.ack[0]);
            ++arrivals;
            misses.push_back(eye.correction);
            stream.pop_front();
        }
        remainder+=1./hz;
        while(remainder+1.e-9>=TickTime)
        {
            remainder-=TickTime;
            const int t=int(sim.state.tick);
            Input cmd;
            cmd.yaw=Pi*.5+.17*std::sin(t*.031);
            cmd.forward=t<104?1.:t<139?-1.:0.;
            cmd.strafe=t>=151 && t<262?.72:t>=262 && t<373?-.72:0.;
            cmd.held=t<94?Sprint:0;
            cmd.tap=t==192?ToggleLow:t==291||t==373?ToggleProne:t==467?BringSidearm:t==554?BringPrimary:0;
            eye.Command(cmd);
            const auto transit=[&](){return std::max(0,int(std::lround(hz*jitter.Range(delay*.00029,delay*.00071))));};
            if(jitter.Unit()*100.>=loss || t>680)uplink.push_back({frame+transit(),cmd});
            else ++drops;
            orders[0].tap=0;
            while(!uplink.empty()&&uplink.front().due<=frame)
            {
                auto& posted=uplink.front().cmd;
                posted.tap|=orders[0].tap;
                ack=posted.serial;orders[0]=posted;uplink.pop_front();
            }
            sim.Advance(orders);
            if(t%2==1)
            {
                if(jitter.Unit()*100.<loss && t<680){++drops;continue;}
                auto& mail=stream.emplace_back();
                mail.due=frame+transit();
                Wire::Writer sent;
                Wire::Encode(sent,sim.state,{ack},sim.events);
                if(!Wire::Decode(sent.data,mail.contents))return false;
            }
        }
        eye.Show(1./hz,remainder/TickTime,{0.,0.});
        const auto& p=eye.display.men[0];
        if(!std::isfinite(p.pos.Sq()) || eye.seen>eye.authority.tick || eye.acknowledged>eye.serial)++mismatch;
        crouch|=p.Low();prone|=p.Down();
        maxPending=std::max(maxPending,eye.Queued());
        maxShift=std::max(maxShift,(p.pos-previous).Length());
        previous=p.pos;
    }
    if(arrivals<306||maxPending>16||mismatch||(!loss && (!prone||!crouch))||(!drops && loss))return false;
    std::sort(misses.begin(),misses.end());
    const double p95=misses[misses.size()*95/100];
    const double settled=(eye.display.men[0].pos-sim.state.men[0].pos).Length();
    std::cout<<"render "<<hz<<"Hz RTT "<<delay<<"ms drops "<<drops<<" max queue "<<maxPending
        <<" p95 correction "<<p95<<"m peak step "<<maxShift<<"m converged "<<settled<<"m\n";
    return settled<.008 && p95<.42 && maxShift<.68;
}
}
int Prediction()
{
    Works works;works.Build(Tenements);
    Arena arena;arena.Build(works);
    int failures=0;
    for(int hz:{30,60,144})for(int delay:{32,92,175})
        if(!SimulateView(arena,hz,delay,delay==175?6:0))++failures;
    std::cout<<"latency failures="<<failures<<"\n";
    return failures;
}
