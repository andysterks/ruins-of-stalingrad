#include "Play/Match.h"

namespace Volga::Play
{
namespace
{
bool Arm(int part){return part>=Thigh && (part-Thigh)%SideCount>=Sleeve-Thigh;}
int Damage(int gun,int part,double distance)
{
    const auto& info=Weapons[gun];
    if(part==Helmet) return 160;
    const double limb=part==Tunic?1.:Arm(part)?.448:.577;
    const double fall=1.-info.falloff*Smooth(12.,88.,distance);
    return int(std::lround(info.damage*fall*limb));
}
}
void Match::Use(int i,const Input& cmd)
{
    auto& p=state.men[i];
    if(cmd.Press(MarkPress)) Mark(i);
    if(cmd.Press(RelayPress)) Relay(i);
    if(p.Climbing()){p.fireGrace=p.loadGrace=0;return;}
    if(state.InHome(i))
    {
        if(cmd.Press(FirePress) || (p.throwing && cmd.Press(ReleaseThrow))) Deny(i,Refusal::Restricted);
        p.throwing=false;p.arm=0.;p.fireGrace=0;
        return;
    }
    if(p.kit>=SmokeCall)
    {
        if(p.fireGrace && p.change<=0.)
        {
            p.fireGrace=0;
            SupportOrder(i);
        }
        return;
    }
    if(p.kit==Bomb)
    {
        if(p.throwing && (cmd.Press(ReleaseThrow) || !cmd.Down(HoldTrigger|ShortLob))) Throw(i);
        return;
    }
    // Inputs are prepared together, then resolved in rotating order.
    // Drop a bot's queued trigger if an earlier shot broke its aim this
    // tick. Never consume a human player's buffered click here.
    if(!(humans&(1<<i)) && (p.lastHit<TickTime*.5 || crew[i].recovery>0.))
    {
        p.fireGrace=0;
        return;
    }
    if(PeekShot(p,i,cmd)) Bullets(i,cmd);
    else if(cmd.Press(FirePress) && p.ammo[p.kit]==0 && p.load<=0.)
    {
        Emit({Kind::Empty,i,-1,0,0,p.pos});
        if(p.reserve[p.kit]) p.load=Weapons[Gun(i,p.kit)].reload;
    }
}
void Match::Bullets(int i,const Input& cmd)
{
    auto& p=state.men[i];
    const int gun=Gun(i,p.kit);
    const auto& data=Weapons[gun];
    auto angles=Sight(p,i,state.tick);
    const double cone=(data.scatter+(1.-p.aim)*.00973+
        Clamp(p.velocity.FlatSq()*.16)*.0068+(p.grounded?0.:.052))*(p.Down()?.613:p.Low()?.823:1.);
    const double scatter=std::sqrt(dice.Unit())*cone;
    const auto r=Direction(dice.Unit()*2.*Pi);
    angles.yaw+=r.x*scatter;angles.pitch+=r.y*scatter;
    const Vec unit=angles.Ray(),eye=p.Eye();
    Kick(p,i,state.tick);
    Impact surface{153.};
    field.scene.Ray(eye,unit,surface);
    int victim=-1,part=-1;
    double length=surface.range;
    const int other=1-Team(i);
    const auto& wire=state.teams[other].wire;
    if(wire.Exists())
    {
        const auto d=DeviceRange(eye,unit,wire.pos);
        if(d<length){length=d;victim=Players+other;}
    }
    // Only rewind the mover that the client could have seen. The muzzle,
    // ammo, cadence, cover, protection and life number are authoritative.
    const uint32_t age=(cmd.seen && cmd.seen<=state.tick)?state.tick-cmd.seen:0u;
    const uint32_t back=std::min({age,12u,uint32_t(std::max(0,historyCount-1))});
    const auto& then=history[(state.tick-back)%history.size()];
    for(int j=0;j<Players;++j)
    {
        if(j==i)continue;
        const auto& current=state.men[j];
        if(!current.Alive() || !then[j].Alive() || then[j].spawn!=current.spawn) continue;
        const auto& target=then[j];
        if(SegmentDistanceSq(target.pos+Up*(.47*target.height),eye,eye+unit*length)>Square(1.52)) continue;
        Strike test{-1,length};
        if(!TracePerson(eye,unit,Pose(target,j),test)) continue;
        length=test.distance;
        victim=j;part=test.part;
    }
    const Vec point=eye+unit*length;
    Emit({Kind::Fired,i,victim,gun,int(surface.paint),point,unit,length});
    for(int j=other;j<Players;j+=2)
    {
        auto& target=state.men[j];
        if(!target.Alive()||state.InHome(j)||target.Safe()) continue;
        const double distance=std::sqrt(SegmentDistanceSq(target.Eye(),eye,point));
        if(distance>2.57 || (target.pos-eye).Sq()<Square(2.24))continue;
        const double effect=(Class(i)==Gunner?.534:.359)*(1.-distance/2.57);
        target.suppressed=Clamp(target.suppressed+effect);
        if(distance<1.26 && j!=victim && target.suppressed<.65)
            Emit({Kind::Distant,i,j,gun,0,target.Eye()-unit*1.4,unit,effect});
    }
    if(victim==-1) return;
    if(victim>=Players){HarmRelay(other,i,int(data.damage*.892),point);return;}
    if(Team(victim)==Team(i))return;
    Wound(victim,i,Damage(gun,part,length),part,point,unit);
}
void Match::Throw(int i)
{
    auto& p=state.men[i];
    p.throwing=false;
    const Charge primed=Prime(p,i,state.tick);
    p.arm=0.;
    auto found=std::find_if(state.charges.begin(),state.charges.end(),[](const Charge& g){return g.time<=0.;});
    if(found==state.charges.end() || p.ammo[Bomb]<=0) return;
    *found=primed;
    p.cooldown=.71;
    p.arm=ThrowFollow;
    p.fireGrace=0;
    --p.ammo[Bomb];
    p.protection=0.;
    p.lastShot=9.; // Returning to the rifle must not cycle its bolt.
    Emit({Kind::Thrown,i,-1,int(p.underhand),0,found->pos,found->velocity});
    p.kit=Primary;p.change=.54;
}
void Match::Wound(int victim,int from,int damage,int part,Vec point,Vec push,double force,int exposed)
{
    auto& p=state.men[victim];
    if(!p.Alive() || p.Safe() || state.InHome(victim) || damage<1) return;
    if(from!=victim && Team(from)==Team(victim)) return;
    p.hp=std::max(0,p.hp-damage);
    p.aid=0.;
    p.lastHit=0.;
    p.suppressed=std::min(1.,p.suppressed+.37);
    Emit({Kind::Hit,from,victim,part,damage,point,push,force});
    auto& help=assist[victim];
    if(p.hp)
    {
        if(from!=victim)help={from,state.tick};
        return;
    }
    if(from!=victim)
    {
        ++state.stats[from].kills;
        auto& squad=state.teams[Team(from)];
        squad.bank=std::min(100,squad.bank+11);
        if(help.actor>=0 && from!=help.actor && state.tick-help.tick<7u*TickRate)
        {
            ++state.stats[help.actor].assists;
            squad.bank=std::min(100,squad.bank+6);
        }
    }
    ++state.stats[victim].deaths;
    Drop(victim);
    p.knocked=DownTime+ReturnTime;
    p.throwing=false;p.arm=0.;
    p.load=p.aid=0.;
    Emit({Kind::Knockout,from,victim,part,exposed,point,push,force});
}
int Match::ExposedLimbs(Vec center,const Skeleton& rig) const
{
    int exposed=0;
    for(int k=0;k<2;++k)
    {
        if(field.scene.Clear(center,rig.elbow[k],.087))exposed|=1<<(2*k);
        if(field.scene.Clear(center,rig.knee[k],.087))exposed|=1<<(2*k+1);
    }
    return exposed;
}
void Match::Explode(int from,Vec center,bool shell)
{
    const double radius=shell?7.13:6.72;
    Emit({Kind::Explosion,from,-1,int(shell),0,center,{},radius});
    const int other=1-Team(from);
    const auto& device=state.teams[other].wire;
    if(device.Exists() && (center-device.pos).Sq()<Square(radius*.79) &&
        field.scene.Clear(center,device.pos+Up*.38,.165)) HarmRelay(other,from,151,center);
    for(int i=0;i<Players;++i)
    {
        auto& man=state.men[i];
        if(!man.Alive() || (man.pos-center).Sq()>Square(radius+1.63) || (i!=from && Team(i)==Team(from))) continue;
        const auto rig=Pose(man,i);
        const Vec mid=(rig.spine+rig.pelvis)*.5;
        const double distance=(center-mid).Length();
        const auto visible=[&](Vec pt){return field.scene.Clear(center,pt,.087);};
        const bool torso=visible(mid),head=visible(rig.head);
        const int exposed=ExposedLimbs(center,rig);
        int cover=0;
        for(int bits=exposed;bits;bits&=bits-1)++cover;
        if(!exposed && !head && !torso) continue;
        const double protection=(torso?.472:0.)+(head?.184:0.)+cover*.086;
        const double force=(1.-Smooth(.77,radius,distance))*protection*(shell?1.16:1.);
        if(force<.017) continue;
        const int power=int(std::round(force*163.));
        Wound(i,from,power,-1,center,Unit(mid-center),force,exposed);
    }
}
}
