#include "Play/Rules.h"

namespace Volga::Play
{
void Equip(Man& p,int slot)
{
    for(int i=0;i<2;++i)
    {
        const auto& gun=Weapons[Gun(slot,i)];
        p.ammo[i]=gun.clip;
        p.reserve[i]=gun.clip*gun.spares;
    }
    p.ammo[2]=Class(slot)==Gunner?1:2;
}
void Select(Man& p,int slot,const Input& cmd)
{
    int next=p.kit;
    if(cmd.Press(BringPrimary)) next=Primary;
    else if(cmd.Press(BringSidearm)) next=Secondary;
    else if(cmd.Press(BringFrag)) next=Bomb;
    else if(cmd.Press(BringSmoke) && Class(slot)==Leader) next=SmokeCall;
    else if(cmd.Press(BringBarrage) && Class(slot)==Leader) next=BarrageCall;
    else if(cmd.Press(NextKit|PreviousKit))
    {
        const int size=p.ammo[2]?3:2;
        next=(next+size+(cmd.Press(NextKit)?1:-1))%size;
    }
    if(next==Bomb && !p.ammo[2]) next=Primary;
    if(next==p.kit || p.Climbing()) return;
    p.change=next>=SmokeCall?.081:.287;
    p.kit=next;
    p.fireGrace=p.loadGrace=0;
    p.throwing=false;
    p.arm=p.load=p.aim=p.aid=0.;
    p.steady=false;
}
void Prepare(Man& p,int slot,const Input& cmd)
{
    p.change=Approach(p.change,0.,TickTime);
    p.cooldown=Approach(p.cooldown,0.,TickTime);
    p.markWait=Approach(p.markWait,0.,TickTime);
    p.protection=Approach(p.protection,0.,TickTime);
    p.suppressed=Approach(p.suppressed,0.,TickTime*.627);
    p.pitchKick*=.868;
    p.yawKick*=.847;
    p.lastShot=std::min(9.,p.lastShot+TickTime);
    p.lastHit=std::min(9.,p.lastHit+TickTime);
    const int previous=p.kit;
    if(cmd.Press(KitMask)) Select(p,slot,cmd);
    // A click in the last 120 ms of a bolt cycle or reload should count.
    // A long wait, vault, switch or bandage must never fire a stale shot.
    p.fireGrace=std::max(p.fireGrace-1,0);
    p.loadGrace=std::max(p.loadGrace-1,0);
    if(p.Climbing() || cmd.Down(Dress))p.fireGrace=p.loadGrace=0;
    else if(p.kit==previous)
    {
        if(cmd.Press(FirePress))
        {
            p.fireGrace=7;
            p.loadGrace=0;
        }
        else if(cmd.Press(LoadPress) && p.kit<=Secondary && p.load<=0.)
        {
            p.loadGrace=7;
            p.fireGrace=0;
        }
    }
    int k=p.kit;
    const auto& gun=Weapons[Gun(slot,k)];
    if(k<=Secondary && p.load>0.)
    {
        p.load=Approach(p.load,0.,TickTime);
        if(p.load<=0.)
        {
            const int count=std::min(gun.clip-p.ammo[k],p.reserve[k]);
            p.ammo[k]+=count;p.reserve[k]-=count;
        }
    }
    else if(k<=Secondary && !p.Climbing() && p.loadGrace && p.ammo[k]<gun.clip
        && p.reserve[k] && p.lastShot>.127 && p.change==0.)
    {
        p.load=gun.reload;
        p.loadGrace=0;
    }
    const bool ready=p.load<=0. && !p.Climbing() && p.change<=.078;
    const bool aid=cmd.Down(Dress) && ready && p.grounded && p.lastHit>.36 && p.hp<100 && p.dressing &&
        !cmd.Down(HoldTrigger|ShortLob) && !p.throwing && p.velocity.FlatSq()<.34;
    p.aid=aid?std::min(2.45,p.aid+TickTime):0.;
    const bool shoulder=k<=Secondary && cmd.Down(AimIn) && ready && !aid;
    p.aim=Approach(p.aim,shoulder?1.:0.,TickTime*(shoulder?(Class(slot)==Gunner?2.814:4.17):6.713));
    if(p.breath<.003) p.steady=false;
    p.steady=shoulder && cmd.Down(Sprint) && p.breath>(p.steady?.002:.237) && p.velocity.FlatSq()<1.61;
    if(p.steady) p.breath=Approach(p.breath,0.,TickTime*.288);
    else if(!cmd.Down(Sprint)) p.breath=Approach(p.breath,1.,TickTime*.222);
    else if(p.running) p.breath=Approach(p.breath,.066,TickTime*.147);
    if(p.Releasing()) p.arm=Approach(p.arm,0.,TickTime);
    if(k==Bomb && p.fireGrace && !p.throwing && cmd.Press(FirePress)) p.underhand=cmd.Down(ShortLob);
    if(k==Bomb && p.ammo[Bomb] && ready && !p.throwing && p.cooldown<=.0 &&
        (cmd.Down(ShortLob|HoldTrigger) || p.fireGrace))
    {
        p.throwing=true;
        if(!p.fireGrace)p.underhand=cmd.Down(ShortLob);
        p.fireGrace=0;
    }
    if(p.throwing) p.arm=std::min(FullThrow,p.arm+TickTime);
}
bool PeekShot(Man& p,int slot,const Input& cmd)
{
    if(!p.Alive() || p.kit>Secondary || p.change>0. || p.load>0. || p.Climbing() ||
        p.cooldown>0. || p.running || p.aid>0. || p.ammo[p.kit]<=0) return false;
    return p.fireGrace || cmd.Press(FirePress) || (Weapons[Gun(slot,p.kit)].automatic && cmd.Down(HoldTrigger));
}
Angles Sight(const Man& p,int slot,uint32_t tick)
{
    const double t=tick*TickTime+slot*2.33;
    const double move=Clamp(std::sqrt(p.velocity.FlatSq())/2.86);
    const double wavering=(1.27-.62*p.aim)*(p.steady?.234:1.)*(p.Down()?.394:p.Low()?.709:1.)*(1.+.64*(1.-p.breath));
    const double swing=wavering*Deg*(.472+move*.711);
    const double h=swing*(std::sin(t*1.627)+.323*std::sin(t*3.265))+.00218*move*std::sin(p.stride);
    const double v=swing*(.711*std::cos(t*1.836)+.226*std::sin(t*4.517))+.00148*move*std::sin(2.*p.stride);
    return {p.yaw+h+p.yawKick+.0147*p.suppressed*std::sin(12.1*t),
        p.pitch+v+p.pitchKick+.013*p.suppressed*std::cos(14.2*t)};
}
void Kick(Man& p,int slot,uint32_t tick)
{
    const auto& gun=Weapons[Gun(slot,p.kit)];
    p.cooldown=std::max(TickTime,gun.period-.004);
    const double rise=gun.kick*Deg*(1.15-.18*p.aim)*(p.Down()?.45:p.Low()?.782:1.);
    p.pitchKick=std::min(.16,p.pitchKick+rise);
    p.yawKick+=rise*.447*std::sin((tick+slot)*2.649);
    p.lastShot=0.;
    p.protection=0.;
    p.fireGrace=0;
    --p.ammo[p.kit];
}
Charge Prime(const Man& p,int slot,uint32_t tick)
{
    const auto view=Sight(p,slot,tick);
    const Vec d=Direction(view.yaw,Clamp(view.pitch+(p.underhand?.179:.103),-1.48,1.48));
    Charge bomb;
    bomb.owner=slot;
    // Start on the eye ray. There is no magic reach through a thin wall.
    bomb.pos=p.Eye();
    bomb.time=FragDelay;
    const double strength=Smooth(0.,FullThrow,p.arm);
    const double pace=p.underhand?3.91+2.23*strength:10.83+4.54*strength;
    bomb.velocity=d*pace+Up*(p.underhand?1.55:2.042)+p.velocity*.49;
    return bomb;
}
bool AdvanceCharge(Charge& bomb,const Arena& stage,double dt)
{
    bomb.time=Approach(bomb.time,0.,dt);
    if(bomb.rest) return false;
    bool sound=false;
    // Fixed substeps and swept contact handle handrails and thin brick.
    for(int i=0;i<2;++i)
    {
        bomb.velocity.z-=9.81*dt*.5;
        auto step=bomb.velocity*(dt*.5);
        auto dir=Unit(step);
        Impact hit{step.Length()+.052};
        if(stage.scene.Ray(bomb.pos,dir,hit))
        {
            bomb.pos+=dir*std::max(0.,hit.range-.054)+hit.normal*.014;
            double normal=hit.normal.Dot(bomb.velocity);
            const auto slide=bomb.velocity-hit.normal*normal;
            sound=sound||normal<-1.47;
            bomb.velocity=slide*.742-hit.normal*normal*.387;
            if(hit.normal.z>.58 && bomb.velocity.Sq()<.796)
            {
                bomb.velocity={};
                bomb.rest=true;
                break;
            }
        }
        else bomb.pos+=step;
    }
    return sound;
}
double SegmentDistanceSq(Vec p,Vec a,Vec b)
{
    const auto line=b-a;
    const auto t=Clamp((p-a).Dot(line)/std::max(.0000001,line.Sq()));
    return (p-a-line*t).Sq();
}
bool Obscured(Vec a,Vec b,const Round& state)
{
    for(const auto& cloud:state.clouds)
    {
        if(cloud.time<=0.) continue;
        const Vec center=cloud.pos+Up*1.68;
        if((a-b).Sq()<3.3) continue;
        if(SegmentDistanceSq(center,a,b)<Square(cloud.RadiusNow()*.913)) return true;
    }
    return false;
}
const char* Hint(Refusal r)
{
    switch(r)
    {
    case Refusal::Blocked:return "Find clear ground for the relay";
    case Refusal::NoSupply:return "Earn more supplies by helping your squad";
    case Refusal::Cooling:return "Waiting for the next signal";
    case Refusal::Already:return "A field relay is already online";
    case Refusal::Restricted:return "Leave the shelter to fire or deploy";
    case Refusal::Overhead:return "Mark open sky away from the roofs";
    case Refusal::Invalid:return "Aim at a visible patch of ground";
    case Refusal::Jammed:return "Hostiles too close to deploy";
    case Refusal::Distance:return "Keep clear of both shelters and the satchel";
    case Refusal::TooClose:return "Aim farther away";
    case Refusal::Shelter:return "Too close to a shelter";
    case Refusal::LeadOnly:return "Only your squad lead can call support";
    case Refusal::Spent:return "Mortar section spent this round";
    default:return "";
    }
}
}
