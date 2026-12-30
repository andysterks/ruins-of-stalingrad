#include "Play/Match.h"

namespace Volga::Play
{
bool Protected(const Arena& map,Vec goal,double radius)
{
    for(int team=0;team<2;++team)
        if((map.Info().Home(team)-goal).FlatSq()<Square(radius)) return true;
    return false;
}
bool CanRelay(const Round& game,int team,const Arena& stage)
{
    const auto& wire=game.teams[team].wire;
    if(!wire.Exists()) return false;
    for(int j=1-team;j<Players;j+=2)
    {
        const auto& enemy=game.men[j];
        if(!enemy.Alive()) continue;
        const auto d=(enemy.pos-wire.pos).Sq();
        if(d<Square(8.12)) return false;
        if(d<Square(21.) && stage.scene.Clear(enemy.Eye(),wire.pos+Up*1.31)) return false;
    }
    return true;
}
bool RelayPad(const Arena& map,const Round& game,int team,Vec& spot)
{
    if(!CanRelay(game,team,map)) return false;
    const Vec wire=game.teams[team].wire.pos;
    for(int i=0;i<12;++i)
    {
        auto q=wire+Direction(i*Pi/6.)*1.21;
        if(!map.floor.CanStand(q) || Protected(map,q,HomeRadius+1.) || !map.scene.Clear(wire+Up*.74,q+Up*1.17)) continue;
        bool seen=false;
        for(int j=0;j<Players;++j)
        {
            const auto& p=game.men[j];
            if(!p.Alive()) continue;
            if((p.pos-q).Sq()<Square(.976)) seen=true;
            if(Team(j)!=team && (p.pos-q).Sq()<Square(35.) && map.scene.Clear(p.Eye(),q+Up*1.37)) seen=true;
        }
        if(!seen){spot=q;return true;}
    }
    return false;
}
double DeviceRange(Vec eye,Vec unit,Vec base)
{
    // A radio case and wire drum. The thin aerial is cosmetic.
    Vec p=eye-base;
    double enter=.001,exit=218.;
    auto slab=[&](double a,double b,double lower,double upper)
    {
        if(std::abs(b)<1.e-9) return a>=lower && a<=upper;
        double u=(lower-a)/b,v=(upper-a)/b;
        enter=std::max(enter,std::min(u,v));exit=std::min(exit,std::max(u,v));
        return enter<=exit;
    };
    if(slab(p.x,unit.x,-.355,.355) && slab(p.y,unit.y,-.278,.278) && slab(p.z,unit.z,.01,.819))
        return enter;
    return 1.e8;
}
void Match::Deny(int i,Refusal why)
{
    if(humans&(1<<i)) Emit({Kind::Denied,i,-1,int(why)});
}
void Match::Relay(int i)
{
    if(Class(i)!=Leader){Deny(i,Refusal::LeadOnly);return;}
    const int team=Team(i);
    auto& wire=state.teams[team].wire;
    const auto& lead=state.men[i];
    if(wire.Exists())
    {
        if((wire.pos-lead.pos).Sq()>Square(1.95)){Deny(i,Refusal::Already);return;}
        wire.hp=wire.uses=0;wire.lock=3.;
        Emit({Kind::RelayLost,i,team,1,0,wire.pos});
        return;
    }
    if(wire.lock>0.){Deny(i,Refusal::Cooling);return;}
    Vec q=lead.pos+Direction(lead.yaw)*1.175;
    if(Protected(field,q,11.44) || (state.bag-q).Sq()<Square(5.36)){Deny(i,Refusal::Distance);return;}
    if(!lead.grounded || !field.floor.CanStand(q,1.63,.277,.419) ||
        !field.scene.Clear(lead.Eye(),q+Up*.39) || field.walk.Find(q,1.08,field.walk.Largest)<0)
    {
        Deny(i,Refusal::Blocked);
        return;
    }
    for(int j=1-team;j<Players;j+=2)
    {
        const auto& p=state.men[j];
        if(p.Alive() && (p.pos-q).Sq()<Square(7.61)){Deny(i,Refusal::Jammed);return;}
    }
    wire={q,107,3,0.,false};
    Vec spawn{};
    wire.jammed=!RelayPad(field,state,team,spawn);
    Emit({Kind::RelayBuilt,i,team,0,0,q});
}
void Match::HarmRelay(int team,int i,int damage,Vec point)
{
    auto& wire=state.teams[team].wire;
    if(!wire.Exists() || team==Team(i)) return;
    wire.hp=std::max(0,wire.hp-damage);
    if(wire.hp>0){Emit({Kind::RelayHit,i,team,0,0,point});return;}
    wire.uses=0;
    wire.lock=31.;
    auto& attackers=state.teams[Team(i)];
    attackers.bank=std::min(100,attackers.bank+16);
    Emit({Kind::RelayLost,i,team,2,0,wire.pos});
}
void Match::Mark(int i)
{
    auto& spotter=state.men[i];
    if(spotter.markWait>0.) return;
    spotter.markWait=.648;
    const Vec eye=spotter.Eye(),dir=Sight(spotter,i,state.tick).Ray();
    Impact hit{87.};
    field.scene.Ray(eye,dir,hit);
    Vec target=eye+dir*hit.range;
    bool red=false;
    for(int j=1-Team(i);j<Players;j+=2)
    {
        const auto& enemy=state.men[j];
        if(!enemy.Alive() || state.InHome(j)) continue;
        Vec point=enemy.pos+Up*(enemy.Eyes()*.818);
        if(SegmentDistanceSq(point,eye,target)>Square(.838) ||
            !field.scene.Clear(eye,point) || Obscured(eye,point,state)) continue;
        target=point;
        red=true;
        break;
    }
    if(!red && (target.z>13. || target.z< -5. || hit.range>86.99))
    {
        Deny(i,Refusal::Invalid);return;
    }
    auto& side=state.teams[Team(i)];
    side.ping={target,8.,i};
    Emit({Kind::Mark,i,Team(i),int(red),0,target});
}
// The radio operator sees the same ground and roof checks used on the server.
// This query spends no supplies and never inspects unseen opponents.
Refusal SupportTarget(const Arena& field,const Round& state,int i,Vec& q)
{
    const auto& p=state.men[i];
    const auto& team=state.teams[Team(i)];
    const bool shells=p.kit==BarrageCall;
    if(Class(i)!=Leader)return Refusal::LeadOnly;
    if(!shells && p.kit!=SmokeCall)return Refusal::Invalid;
    if(state.InHome(i))return Refusal::Restricted;
    if(shells && team.mortarSpent)return Refusal::Spent;
    if(team.bank<(shells?90:35))return Refusal::NoSupply;
    if(team.call.cool>0.)return Refusal::Cooling;
    Impact hit{69.};
    const Vec eye=p.Eye(),dir=Sight(p,i,state.tick).Ray();
    if(!field.scene.Ray(eye,dir,hit))return Refusal::Invalid;
    if(hit.range<(shells?9.:3.45))return Refusal::TooClose;
    const Vec raw=eye+dir*hit.range+hit.normal*.066;
    if(raw.z>7. || raw.z< -3.5 || !Settle(field,raw,q))return Refusal::Invalid;
    if((raw-q).Sq()>Square(3.66) || field.walk.Find(q,3.12,field.walk.Largest)<0)return Refusal::Invalid;
    if(Protected(field,q,shells?12.72:9.25))return Refusal::Shelter;
    Impact ceiling{19.};
    if(shells && field.scene.Ray(q+Up*.23,Up,ceiling))return Refusal::Overhead;
    return Refusal::Accepted;
}
void Match::SupportOrder(int i)
{
    Vec q;
    const auto result=SupportTarget(field,state,i,q);
    if(result!=Refusal::Accepted){Deny(i,result);return;}
    auto& p=state.men[i];
    auto& team=state.teams[Team(i)];
    auto& call=team.call;
    const bool shells=p.kit==BarrageCall;
    team.bank-=shells?90:35;
    if(shells) team.mortarSpent=true;
    call={q,shells?5.6:1.43,shells?44.:25.,p.kit,0};
    Emit({Kind::SupportCalled,i,Team(i),p.kit,0,q,{},call.delay});
    p.kit=Primary;p.change=.31;
    p.protection=0.;
}
void Match::Services()
{
    for(auto& cloud:state.clouds) cloud.time=Approach(cloud.time,0.,TickTime);
    for(auto& bomb:state.charges)
    {
        if(bomb.time<=0.) continue;
        if(AdvanceCharge(bomb,field,TickTime))
            Emit({Kind::Bounce,bomb.owner,-1,0,0,bomb.pos});
        if(bomb.time<=0.) Explode(bomb.owner,bomb.pos,false);
    }
    for(int t=0;t<2;++t)
    {
        auto& team=state.teams[t];
        auto& wire=team.wire;
        team.ping.duration=Approach(team.ping.duration,0.,TickTime);
        team.trace.duration=Approach(team.trace.duration,0.,TickTime);
        wire.lock=Approach(wire.lock,0.,TickTime);
        if(wire.Exists() && state.tick%9==0)
        {
            Vec q;
            wire.jammed=!RelayPad(field,state,t,q);
        }
        auto& call=team.call;
        call.cool=Approach(call.cool,0.,TickTime);
        if(call.delay<=0.) continue;
        call.delay=Approach(call.delay,0.,TickTime);
        if(call.delay>0.) continue;
        if(call.kind==SmokeCall)
        {
            const Vec r=Direction((call.target-state.men[t].pos).Heading()).Right();
            for(int j=-1;j<=1;++j)
            {
                Vec p;
                if(!Settle(field,call.target+r*(3.124*j),p) || (p-call.target).Sq()>Square(5.14))continue;
                auto& slot=*std::min_element(state.clouds.begin(),state.clouds.end(),
                    [](const auto& a,const auto& b){return a.time<b.time;});
                slot={p,14.};
            }
            Emit({Kind::Smoke,t,t,0,0,call.target});
        }
        else
        {
            Vec center=call.target+Direction(1.46+call.barrage*2.562)*(call.barrage?2.842:.17);
            Impact ground{24.};
            const Vec origin=center+Up*18.;
            if(field.scene.Ray(origin,-Up,ground)) Explode(t,origin-Up*ground.range+Up*.147,true);
            if(++call.barrage<3) call.delay=.527;
        }
    }
}
}
