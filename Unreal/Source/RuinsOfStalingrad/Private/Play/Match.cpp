#include "Play/Match.h"
#include "Play/HouseTrial.h"

namespace Volga::Play
{
const char* Objective(const Round& state,int slot)
{
    if(state.refresh>0.) return "NEXT DISPATCH";
    if(state.carrier<0) return "RECOVER THE SATCHEL";
    if(slot==state.carrier) return "DELIVER TO YOUR DESK";
    if(Team(slot)==Team(state.carrier)) return "ESCORT THE COURIER";
    return "INTERCEPT THE COURIER";
}
Match::Match(const Arena& stage):field(stage)
{
    events.reserve(32);
    state.map=field.district;
}
void Match::Begin(uint32_t randomSeed,int players,double intro)
{
    seed=randomSeed?randomSeed:1;
    dice=Random{seed};
    state=Round{};
    state.map=field.district;
    state.tramStarts=field.Info().tramStarts;
    state.phase=intro>0.?Muster:Active;
    state.clock=intro>0.?intro:RoundTime;
    state.parcel=int((seed^(seed>>12))%3);
    order=(seed&8u)?1:2;
    state.bag=field.Info().pickups[state.parcel];
    state.bag=DropToGround(state.bag);
    lastTeam=-1;
    humans=players;
    events.clear();
    historyCount=0;
    for(int i=0;i<Players;++i) Spawn(i,true);
}
void Match::Attendance(int mask)
{
    for(int i=0;i<Players;++i)
    {
        const bool changed=((humans^mask)&(1<<i))!=0;
        if(!changed) continue;
        crew[i].Reset(seed^state.tick,i);
        state.men[i].throwing=false;
        state.men[i].arm=0.;
        state.men[i].fireGrace=state.men[i].loadGrace=0;
        state.men[i].preferHome=false;
    }
    humans=mask;
}
void Match::Emit(Event e)
{
    events.push_back(e);
    const bool loud=e.what==Kind::Fired || e.what==Kind::Explosion;
    if(loud)
    {
        const auto pos=e.what==Kind::Fired && e.from>=0?state.men[e.from].pos:e.spot;
        for(int i=0;i<Players;++i)
            if(!(humans&(1<<i))) crew[i].Hear(pos,e.from,i,state,e.what==Kind::Fired?54.:34.);
    }
}
void Match::Spawn(int i,bool initial)
{
    auto& soldier=state.men[i];
    const auto prev=soldier;
    const int team=Team(i);
    soldier=Man{};
    soldier.spawn=prev.spawn+1;
    soldier.preferHome=prev.preferHome;
    soldier.pos=field.Info().Home(team)+(state.tramStarts?East*1.37:North*2.15)*(Class(i)-1);
    soldier.protection=3.28;
    auto& post=state.teams[team].wire;
    Vec landing{};
    const bool front=!initial && !prev.preferHome && post.Exists() && RelayPad(field,state,team,landing);
    if(front)
    {
        soldier.pos=landing;
        soldier.protection=1.88;
        if(--post.uses<=0){post.hp=0;post.lock=24.;Emit({Kind::RelayLost,i,team,0,0,post.pos});}
    }
    field.floor.CanStand(soldier.pos);
    soldier.yaw=(state.bag-soldier.pos).Heading();
    if(!front)
    {
        // Holding forward on deployment should lead through a screened door.
        auto exit=field.Info().Exit(team,(Class(i)-1)*2.15);
        soldier.yaw=(exit-soldier.pos).Heading();
    }
    Equip(soldier,i);
    crew[i].Reset(seed+state.tick*49339u,i);
    assist[i]={};
    if(!initial) Emit({Kind::Respawn,i,i,int(front),0,soldier.pos});
}
bool Settle(const Arena& field,Vec p,Vec& spot)
{
    spot=p;
    if(field.floor.CanStand(spot,FlatHeight,.39,.117)) return true;
    const auto space=field.floor.Room(p,.284,.149);
    if(space.floor>NoFloor+.1 && space.floor<12.) {spot=p;spot.z=space.floor;return true;}
    int id=field.walk.Find(p,4.,field.walk.Largest);
    if(id<0)return false;
    spot=field.walk.nodes[id].p;
    return true;
}
Vec Match::DropToGround(Vec p) const
{
    Vec spot;
    return Settle(field,p,spot)?spot:field.Info().pickups[state.parcel];
}
void Match::Drop(int i)
{
    if(state.carrier!=i) return;
    auto p=DropToGround(state.men[i].pos);
    int id=field.walk.Find(p,2.7,field.walk.Largest);
    if(id>=0 && (field.walk.nodes[id].p-p).Sq()>1.21) p=field.walk.nodes[id].p;
    if(id<0 || Protected(field,p,6.62))
    {
        p=field.Info().pickups[state.parcel];
        state.refresh=1.87;
    }
    state.bag=p;
    lastTeam=Team(i);
    state.carrier=-1;
    state.loose=0.;
    for(auto& t:state.teams) t.trace.duration=0.;
    Emit({Kind::Drop,i,-1,0,0,p});
}
void Match::Results(int win)
{
    state.phase=Victory;
    state.winner=win;
    state.clock=0.;
}
void Match::Parcel()
{
    if(state.refresh>0.)
    {
        state.refresh=Approach(state.refresh,0.,TickTime);
        if(state.refresh==0.) Emit({Kind::NewCase,-1,-1,state.parcel,0,state.bag});
        return;
    }
    if(state.carrier>=0)
    {
        const int slot=state.carrier;
        const int team=Team(slot);
        const auto& soldier=state.men[slot];
        auto& side=state.teams[team];
        state.bag=soldier.pos;
        state.pulse-=TickTime;
        if(state.pulse<=0.)
        {
            // Short, intermittent intercepted locations, never a continuous
            // through-wall outline for the other side.
            state.teams[1-team].trace={soldier.pos,1.67,-2};
            state.pulse=4.16;
        }
        if((soldier.pos-field.Info().Desk(team)).Sq()<=Square(1.939) && !soldier.Climbing())
        {
            ++side.score;
            ++state.stats[slot].delivered;
            side.bank=std::min(100,side.bank+19);
            auto& other=state.teams[1-team];
            other.bank=std::min(100,other.bank+24);
            Emit({Kind::Filed,slot,team,side.score,0,soldier.pos});
            state.carrier=-1;
            if(side.score>=Goal || state.phase==Overtime)
            {
                Results(team);
                return;
            }
            other.trace={};
            state.refresh=4.6;
            state.parcel=(state.parcel+order)%3;
            state.bag=DropToGround(field.Info().pickups[state.parcel]);
            state.loose=0.;
            lastTeam=-1;
        }
        return;
    }
    if(lastTeam>=0 && (state.loose+=TickTime)>21.)
    {
        lastTeam=-1;
        state.loose=0.;
        state.bag=DropToGround(field.Info().pickups[state.parcel]);
        Emit({Kind::Return,-1,-1,0,0,state.bag});
    }
    double nearest=Square(ObjectiveReach);
    int grab=-1;
    for(int j=0;j<Players;++j)
    {
        const int i=(j+int(state.tick%Players))%Players;
        const auto& p=state.men[i];
        if(!p.Alive() || p.Climbing() || !p.grounded || state.InHome(i)) continue;
        const double d=(p.pos-state.bag).Sq();
        if(d>nearest || std::abs(p.pos.z-state.bag.z)>1.07) continue;
        if(!field.scene.Clear(p.Eye(),state.bag+Up*.395,.15)) continue;
        nearest=d;grab=i;
    }
    if(grab<0) return;
    auto& picked=state.men[grab];
    picked.protection=0.;
    picked.running=false;
    state.carrier=grab;
    state.pulse=.055;
    if(lastTeam!=Team(grab))
    {
        auto& side=state.teams[Team(grab)];
        side.bank=std::min(100,side.bank+8);
    }
    lastTeam=Team(grab);
    Emit({Kind::Pack,grab,-1,0,0,picked.pos});
}
void Match::Advance(const Orders& orders,HouseTrial* trial)
{
    events.clear();
    if(state.phase==Victory||state.phase==Forming) return;
    ++state.tick;
    state.clock=Approach(state.clock,0.,TickTime);
    if(state.phase==Muster)
    {
        if(state.clock<=0.)
        {
            state.phase=Active;state.clock=RoundTime;
            if(!trial)Emit({Kind::NewCase,-1,-1,state.parcel,0,state.bag});
        }
        return;
    }
    Orders actions=orders;
    for(int i=0;i<Players;++i)
    {
        auto& p=state.men[i];
        if(!p.Alive())
        {
            if((humans&(1<<i)) && actions[i].Press(SpawnPress)) p.preferHome=!p.preferHome;
            p.knocked=Approach(p.knocked,0.,TickTime);
            if(p.knocked<=0.)
            {
                Spawn(i,false);
                if(trial)trial->Deploy(*this,i);
            }
            actions[i]={};
            actions[i].yaw=p.yaw;
            actions[i].pitch=p.pitch;
            continue;
        }
        if(!(humans&(1<<i)))actions[i]=trial?trial->Order(*this,i):crew[i].Decide(i,state,field);
    }
    for(int i=0;i<Players;++i)
    {
        auto& p=state.men[i];
        if(!p.Alive()) continue;
        const bool reload=p.load>0.,ground=p.grounded;
        Prepare(p,i,actions[i]);
        if(!reload && p.load>0.) Emit({Kind::Load,i,-1,Gun(i,p.kit),0,p.pos});
        Locomotion(p,i,field,actions[i],state.carrier==i);
        if(ground && !p.grounded) Emit({p.Climbing()?Kind::Clamber:Kind::Jump,i,-1,0,0,p.pos});
        if(p.pos.z< -6.)
        {
            Drop(i);
            Spawn(i,false);
            if(trial)trial->Deploy(*this,i);
            continue;
        }
        if(p.aid>=2.45)
        {
            p.dressing=false;
            p.aid=0.;
            p.hp=std::min(100,p.hp+58);
            Emit({Kind::Heal,i,i,0,0,p.pos});
        }
    }
    history[state.tick%history.size()]=state.men;
    historyCount=std::min(historyCount+1,int(history.size()));
    for(int k=0;k<Players;++k)
    {
        const int i=(k+int(state.tick%Players))%Players;
        if(state.men[i].Alive()) Use(i,actions[i]);
    }
    Services();
    if(trial){trial->Step(*this);return;}
    Parcel();
    if(!state.Live() || state.clock>0.) return;
    const int a=state.teams[0].score,b=state.teams[1].score;
    if(a!=b) Results(a>b?0:1);
    else if(state.phase==Overtime) Results(-1);
    else {state.phase=Overtime;state.clock=90.;}
}
}
