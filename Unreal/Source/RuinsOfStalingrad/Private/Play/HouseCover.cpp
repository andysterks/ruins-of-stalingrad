#include "Play/HouseTrial.h"

namespace Volga::Play
{
namespace
{
// Infer a rough incoming direction from the passing round. Never use the
// unseen shooter's position as a target or inject a sighting into the brain.
Vec IncomingBearing(const Event& shot,const Man& me,const Brain& brain)
{
    const auto back=-shot.direction;
    if(brain.visible && Unit(brain.seen-me.Eye()).Dot(back)>.88)return brain.seen;
    const double sector=Pi/8.;
    const auto direction=Direction(std::round(back.Heading()/sector)*sector,
        std::round(back.Elevation()/.12)*.12);
    auto source=me.Eye()+direction*14.;
    source.z=std::max(source.z,1.42);
    return source;
}
bool FindHollow(const Match& game,const HouseTrial& trial,int slot,Vec danger,Vec& dest)
{
    const auto& map=game.field;
    const auto& state=game.state;
    const auto& me=state.men[slot];
    const Vec start=me.pos;
    if(start.z>1.1)return false;
    // Do not abandon a good wall or take a long detour for a distant hole.
    if(start.z>=0. && !map.scene.Clear(start+Up*LowEye,danger))return false;
    double best=6.35;
    bool found=false;
    const auto test=[&](Vec at){
        const double run=std::sqrt((at-start).FlatSq());
        if(run>=best)return;
        const auto space=map.floor.Room(at.Flat(),.52);
        at.z=space.floor;
        if(at.z>-.39 || at.z< -2. || !space.fits(at.z,FullHeight))return;
        const auto face=Unit((danger-at).Flat());
        if((danger-at).FlatSq()<Square(2.8))return;
        // On a slope the head can be higher than the feet. Check the
        // exposed end and the torso against actual bullet collision.
        const Vec head=at+face*.39;
        const auto grade=map.floor.Room(head,.54,.12).floor;
        if(map.scene.Clear(head+Up*(.56+Clamp(grade-at.z,0.,.24)),danger) ||
            map.scene.Clear(at-face*.32+Up*.49,danger))return;
        for(int j=Team(slot);j<Players;j+=2)
        {
            if(j==slot || !state.men[j].Alive())continue;
            const auto& ally=trial.refuge[j];
            if((state.men[j].pos-at).FlatSq()<Square(.85) ||
                (ally.react && (ally.spot-at).FlatSq()<Square(1.12)))return;
        }
        if(!map.floor.Path(start,at))return;
        best=run;dest=at;found=true;
    };
    for(const auto& pit:trial.craters)
    {
        if((pit.spot-start).FlatSq()>Square(pit.radius+best))continue;
        if(start.z<-.38 && (pit.spot-start).FlatSq()<Square(pit.radius))
        {
            test(start);
            if(best<.01)break;
        }
        test(pit.spot);
        // Probe inside the bowl, including the near bank. The nearest
        // reachable cover may no longer be the centre after a second hit.
        for(int j=0;j<8;++j)test(pit.spot+Direction(j*Pi*.25)*(pit.radius*.46));
    }
    return found;
}
}

void HouseTrial::IncomingFire(const Match& match)
{
    const auto& state=match.state;
    for(const auto& shot:match.events)
    {
        if(shot.what!=Kind::Fired || shot.from<0)continue;
        for(int i=1-Team(shot.from);i<Players;i+=2)
        {
            const auto& p=state.men[i];
            const auto& brain=match.crew[i];
            if((match.humans&(1<<i)) || !p.Alive() || p.Safe() || state.InHome(i) ||
                p.Climbing() || !p.grounded || brain.dodge>0. || p.kit>Secondary)continue;
            auto& plan=refuge[i];
            if(p.spawn!=plan.life)plan={};
            if(state.tick<plan.retry)continue;
            // The bullet's travel ends at its first impact. A gunshot
            // elsewhere in the block is only a sound, not suppression.
            if(shot.to!=i)
            {
                const auto eye=p.Eye();
                const auto closest=shot.spot-shot.direction*Clamp((shot.spot-eye).Dot(shot.direction),0.,shot.strength);
                if((closest-eye).Sq()>Square(1.41) || !match.field.scene.Clear(eye,closest,.05))continue;
            }
            if(plan.react)
            {
                if(plan.low)plan.leave=std::min(plan.limit,state.tick+2*TickRate);
                continue;
            }
            plan.life=p.spawn;
            plan.retry=state.tick+TickRate/4;
            if(!FindHollow(match,*this,i,IncomingBearing(shot,p,brain),plan.spot))continue;
            plan.react=state.tick+8+(i*3+state.tick)%7;
            plan.limit=plan.react+3*TickRate;
        }
    }
}

bool HouseTrial::TakeCover(Match& match,int i,Input& input)
{
    auto& plan=refuge[i];
    if(!plan.react)return false;
    const auto& p=match.state.men[i];
    const auto tick=match.state.tick;
    if(plan.life!=p.spawn){plan={};return false;}
    auto& brain=match.crew[i];
    const auto delta=plan.spot-p.pos;
    // An inbound grenade or air raid overrides shelter. Release prone
    // explicitly even when the escape direction requires backing up.
    const bool flee=brain.dodge>0.;
    // An active close threat at the lip gets one extra beat. Do not
    // stand up mid-aim just because the ordinary two-second hold ended.
    const bool watching=brain.visible && (brain.seen-p.Eye()).Sq()<Square(8.) &&
        match.field.scene.Clear(p.Eye(),brain.seen);
    const bool done=plan.low && tick>=plan.leave+(watching?TickRate/2:0) && p.aid<=0.;
    if(flee || p.Climbing() || p.kit>Secondary || done || tick>=plan.limit ||
        (plan.low && p.pos.z>-.25))
    {
        if(plan.low && p.flat)input.tap|=ToggleProne;
        if(plan.low && !flee)input.held&=~uint16_t(HoldDuck);
        plan={};
        plan.life=p.spawn;plan.retry=tick+TickRate/2;
        brain.decision=brain.think=brain.stuck=brain.duck=0.;
        return false;
    }
    if(tick<plan.react)return false;
    if(!plan.low && p.grounded && p.pos.z<-.34 && delta.FlatSq()<Square(.4))
    {
        plan.low=true;
        plan.leave=tick+2*TickRate;
        plan.limit=tick+5*TickRate;
    }
    // Use regular movement and stance inputs. Keep reloads, bandaging and
    // observation, without firing through the bank or teleporting into it.
    // If someone crests the rim the bot can still defend itself. Preserve
    // its usual sight, aim and reaction checks, never grant a free shot.
    const bool exposed=plan.low && p.Down() && p.height<=FlatHeight+.01 && brain.visible &&
        match.field.scene.Clear(p.Eye(),brain.seen);
    input.tap&=uint16_t(LoadPress|BringPrimary|BringSidearm|(exposed?FirePress:0));
    input.held&=uint16_t(exposed?(AimIn|HoldTrigger):0);
    if(!plan.low)
    {
        const auto axis=Direction(input.yaw);
        const auto travel=Unit(delta.Flat())*Clamp(std::sqrt(delta.FlatSq())*1.75);
        input.forward=travel.Dot(axis);
        input.strafe=travel.Dot(axis.Right());
        if(input.forward>.56)input.held=Sprint;
        if(p.flat)input.tap|=ToggleProne;
    }
    else
    {
        input.forward=input.strafe=0.;
        if(!p.flat)input.tap|=ToggleProne;
        if(p.hp<56 && p.dressing && !brain.visible && p.lastHit>.48)input.held=Dress;
    }
    return true;
}
}
