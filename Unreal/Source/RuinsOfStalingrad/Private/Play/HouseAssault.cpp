#include "Play/HouseTrial.h"

namespace Volga::Play
{
using namespace Volga::Breakage;
namespace
{
bool Computer(const Match& m,int i){return !(m.humans&(1<<i));}
bool AtRisk(const Round& state,int runner,Vec at,double limit)
{
    // The firing solution is the requested mark, never a peek at the
    // dispersion of a future bomb or a wall's hidden fracture seed.
    for(int i=Team(runner);i<Players;i+=2)
    {
        if(i==runner)continue;
        const auto& mate=state.men[i];
        if(mate.Alive() && ((mate.pos-at).FlatSq()<Square(limit) ||
            (mate.pos+mate.velocity*.65-at).FlatSq()<Square(limit)))return true;
    }
    return false;
}
bool CanWork(const Round& state,int i)
{
    const auto& p=state.men[i];
    return p.Alive() && !state.InHome(i) && p.grounded && !p.Safe() &&
        !p.throwing && !p.Climbing() && p.kit<=Secondary && !p.load && !p.change &&
        !p.aid && !p.fireGrace && p.lastHit>.73 && p.lastShot>.38;
}
double ClearanceFor(Source type){return IsBarrage(type)?ScatterRadius(type)+(type==Source::Artillery?4.7:3.4):type==Source::Pass?9.75:7.15;}
}

Input HouseTrial::Order(Match& match,int i)
{
    auto& brain=match.crew[i];
    const auto& me=match.state.men[i];
    const double side=Team(i)?1.:-1.;
    const double flank=Class(i)==Leader?-1.:Class(i)==Rifle?1.:.0;
    const double toward=house.goal==West17?-1.:1.;
    Vec post{side*flank*8.3,toward*17.81,0.};
    // Both riflemen take their own end doorway before moving to the
    // firing post. A single long path used to send one past his door.
    if(Class(i)==Rifle && toward*me.pos.y<13.36 && side*me.pos.x>9.33)
        post={side*12.48,toward*14.37,0.};
    if(house.owner==Team(i) && Class(i)==Gunner)post={side*11.35,toward*17.53,Height};
    const int team=Team(i);
    const bool working=sapper.slot==i && !busy;
    if(working && !sapper.radio)post=sapper.stand;
    else if(!busy && team==breachedBy && house.owner!=team && Class(i)!=Gunner &&
        match.state.tick<breachUntil && !Inside(house.goal,me.pos) &&
        (me.pos-breach).FlatSq()<Square(20.))post=breach;

    const auto& hole=refuge[i];
    if(hole.react && hole.life==me.spawn && match.state.tick>=hole.react)
    {
        brain.cover=hole.spot;
        brain.duck=.8;
        post=hole.spot;
    }
    auto input=brain.Decide(i,match.state,match.field,&post);
    input.tap&=~uint16_t(BringBarrage);
    if(TakeCover(match,i,input))
    {
        if(working)sapper.fitting=false;
        brain.last=input;
        return input;
    }
    if(!working)return input;
    // The approach still uses normal route finding, reaction delay, cover,
    // weapons and grenade avoidance. Only take over the last step and hands.
    sapper.fitting=false;
    const auto delta=sapper.stand-me.pos;
    if(!sapper.radio && (delta.FlatSq()>Square(1.) || std::abs(delta.z)>.36 ||
        (!planting[i].ticks && !match.field.floor.Path(me.pos,sapper.stand))))return input;
    if(!CanWork(match.state,i) || brain.dodge>0. || brain.duck>.14 ||
        (brain.visible && !planting[i].ticks && (brain.seen-me.Eye()).Sq()<Square(13.)))return input;

    input={};
    if(!sapper.radio)input.held=HoldDuck;
    const Vec to=sapper.face-me.Eye();
    input.yaw=Wrap(me.yaw+Clamp(Wrap(to.Heading()-me.yaw),-.086,.086));
    input.pitch=Approach(me.pitch,to.Elevation(),.053);
    const auto f=Direction(input.yaw);
    if(!sapper.radio && delta.FlatSq()>.009)
    {
        const Vec move=Unit(delta.Flat())*Clamp(std::sqrt(delta.FlatSq())*3.1);
        input.forward=f.Dot(move);
        input.strafe=f.Right().Dot(move);
    }
    else if((sapper.radio || me.height<LowHeight+.01) && me.velocity.FlatSq()<.02 &&
        Direction(input.yaw,input.pitch).Dot(Unit(to))>.9997)
        sapper.fitting=true;
    brain.last=input;
    return input;
}

bool HouseTrial::SendPlane(Match& match,int team)
{
    const auto& state=match.state;
    const int i=team;
    // If aircraft are refuelling, cover an assault with the squad's one
    // barrage. The decision sees only the circle, never impact spots.
    const bool barrage=!AirReady(team);
    if(!Computer(match,i) || (barrage && (!BarrageReady(team) || state.clock<12.)) ||
        !CanWork(state,i) || refuge[i].react)return false;
    const auto& leader=state.men[i];
    const auto& brain=match.crew[i];
    if(brain.visible && (brain.seen-leader.pos).Sq()<Square(16.))return false;
    const Vec eye=leader.Eye();
    const House h=house.goal;
    const auto local=Orient(h,eye);
    const auto row=local.y<Center(Hall)?Rear:Street;
    const auto& structure=structures[h];
    double best=-1.e9;
    Vec face;
    Source selected=Source::Dive;
    for(int n=-4;n<=4;++n)
    {
        if(!barrage && structure.Gone(n,Room,row))continue;
        const auto at=Orient(h,{Width*n,Center(row),4.89});
        // Keep each faction's opening tactic. Later, spread a pass over
        // intact rooms or finish a weakened bay with a single aimed dive.
        const bool weak=structure.Gone(n,Lower,row) || structure.Gone(n,Roof,row);
        const bool sighting=state.tick<sightUntil[team];
        // Only a sighting near this room justifies a precision strike.
        // Other sightings still help choose a side of the house.
        const bool spotted=sighting && (sight[team]-at).Sq()<Square(Width*.64);
        const bool precision=flights[team]==0 ? !team : weak || spotted || state.clock<35.;
        // Heavy rounds can open a solid roof. Against exposed rooms
        // use the tighter, faster mortar pattern.
        const auto battery=!weak && state.clock>16.?Source::Artillery:Source::Mortars;
        const Source type=barrage?battery:precision?Source::Dive:Source::Pass;
        const double clearance=ClearanceFor(type);
        for(double dx:{-1.38,1.38})
        {
            const Vec wall=Orient(h,{Width*n+dx,Center(row),4.89});
            // The occupied address and its layout are public. Captains can
            // mark it from shelter, without learning where a hidden enemy is.
            const auto dir=Unit(wall-eye);
            const auto landing=Orient(h,{Width*n+dx,Center(row)-Outward(row)*1.08,6.62});
            const auto stop=eye+leader.velocity.Flat()*(leader.velocity.Flat().Length()/36.8);
            if(AtRisk(state,i,landing,clearance) || (landing-stop).FlatSq()<Square(clearance+.21))continue;
            const double contact=sighting?std::sqrt((sight[team]-at).FlatSq()):std::abs(Width*n);
            const double score=(structure.Gone(n,Lower,row)?4.:0.)-contact*.53-(wall-eye).Length()*.029-
                (structure.Gone(n,Roof,row)?2.:0.)+dir.Dot(Direction(leader.yaw,leader.pitch));
            if(score>best){best=score;face=landing;selected=type;}
        }
    }
    if(best< -1.e6)return false;
    sapper={i,leader.spawn,state.tick,leader.pos,face,false,true};
    sapper.aircraft=selected;
    return true;
}

bool HouseTrial::SendSapper(Match& match,int team)
{
    const auto& state=match.state;
    const auto h=house.goal;
    const auto& structure=structures[h];
    // Use the rifleman's own charge first. In a computer-led squad the
    // leader can follow up on another push without taking a human's kit.
    for(int i:{team+2,team})
    {
        const auto& man=state.men[i];
        if(!Computer(match,i) || chargeUsed[i] || !man.Alive() || man.Climbing() || refuge[i].react ||
            Inside(h,man.pos) || (i==team && flights[team]==0 && state.clock>60.))continue;
        double best=-1.e9;
        Vec post,brick;
        int chosen=0;
        for(auto row:{Street,Rear})for(int n=-4;n<=4;++n)
        {
            if(structure.Gone(n,Lower,row))continue;
            const double outside=Outward(row);
            for(double dx:{-1.398,1.398})
            {
                const double x=Width*n+dx;
                auto stand=Orient(h,{x,Center(row)+.835*outside,0.});
                const auto face=Orient(h,{x,Center(row),.97});
                if(AtRisk(state,i,face,5.72))continue;
                if(!match.field.floor.CanStand(stand,FullHeight,.32) ||
                    match.field.walk.Find(stand,.74,match.field.walk.Largest)<0)continue;
                const auto eye=stand+Up*LowEye;
                const auto dir=Unit(face-eye);
                Impact wall{1.09};
                if(!match.field.scene.Ray(eye,dir,wall)||wall.range<.32 ||
                    std::abs(wall.normal.y)<.79 || (eye+dir*wall.range-face).Sq()>.235)continue;
                const double approach=std::sqrt((man.pos-stand).FlatSq());
                const bool nextToHole=structure.Gone(n-1,Lower,row)||structure.Gone(n+1,Lower,row);
                const bool weak=structure.Gone(n,Roof,row) || nextToHole;
                double score=(weak?10.5:0.)-.55*approach-.258*std::abs(x)-(lastBay[team]==n?5.:0.);
                if(state.tick<sightUntil[team])
                {
                    score-=.31*std::sqrt((stand-sight[team]).FlatSq());
                    if(match.field.scene.Clear(eye,sight[team]))score-=7.;
                }
                if(score>best){best=score;post=stand;brick=face;chosen=n;}
            }
        }
        if(best< -1.e6)continue;
        sapper={i,man.spawn,state.tick,post,brick};
        lastBay[team]=chosen;
        match.crew[i].decision=0.;
        return true;
    }
    return false;
}

void HouseTrial::Assault(Match& match)
{
    const auto& state=match.state;
    const auto now=state.tick;
    const auto cancel=[&](){
        if(sapper.slot>=0)
        {
            Cancel(sapper.slot);
            match.crew[sapper.slot].decision=0.;
        }
        sapper={};
        tryAgain=now+2*TickRate;
    };
    if(defending!=house.owner)
    {
        defending=house.owner;
        since=now;
        cancel();
    }
    if(defending<0 || busy)return;
    for(int i=0;i<Players;++i)
        if(!Computer(match,i) && planting[i].ticks)
        {
            // Finish the player's hold first. A bot order cannot silently
            // replace a charge the player is in the middle of fastening.
            if(sapper.slot>=0)cancel();
            return;
        }
    const int team=1-defending;
    for(int i=team;i<Players;i+=2)
    {
        const auto& brain=match.crew[i];
        const auto& ping=state.teams[team].ping;
        if(!Computer(match,i) || !state.men[i].Alive())continue;
        if(brain.visible && Inside(house.goal,brain.seen))
        {
            sight[team]=brain.seen;
            sightUntil[team]=now+10*TickRate;
        }
        else if(ping.duration>3. && Inside(house.goal,ping.pos))
        {
            sight[team]=ping.pos;
            sightUntil[team]=now+4*TickRate;
        }
    }
    // Ownership and a friendly capture in progress are public signals.
    // If the assault is already winning, spare the house and keep moving.
    if((house.taking==team && house.ticks>TickRate/2) || state.clock<5.2)
    {
        if(sapper.slot>=0)cancel();
        return;
    }
    if(sapper.slot>=0)
    {
        const int i=sapper.slot;
        const auto& me=state.men[i];
        const bool plane=sapper.radio;
        if(!Computer(match,i) || !me.Alive() || me.spawn!=sapper.life || Team(i)!=team ||
            now-sapper.started>(plane?3u:18u)*TickRate ||
            (state.clock<(plane?6.2:10.2) && !planting[i].ticks))
        {
            cancel();
            return;
        }
        if(!sapper.fitting)
        {
            sapper.aligned=0;
            if(planting[i].ticks)cancel();
            return;
        }
        const Vec dir=Direction(me.yaw,me.pitch);
        if(plane)
        {
            if(++sapper.aligned<TickRate/2)return;
            Target mark;
            const auto clearance=ClearanceFor(sapper.aircraft);
            if(!CanWork(state,i) || !Plot(match.field,structures,sapper.aircraft,sapper.face,mark)
                || mark.side!=house.goal || !OnBuilding(house.goal,mark.order)
                || AtRisk(state,i,mark.order,clearance)
                || (mark.order-me.pos).FlatSq()<Square(clearance)
                || !Arm(mark,i)){cancel();return;}
        }
        else
        {
            if(AtRisk(state,i,sapper.face,5.28)){cancel();return;}
            const auto step=Plant(match,i,dir);
            if(step==Placement::Working)return;
            const auto mark=planting[i].mark;
            if(step!=Placement::Ready || !OnBuilding(house.goal,mark.point) ||
                !Arm(mark,i)){cancel();return;}
        }
        restUntil[team]=now+29*TickRate;
        return;
    }
    if(now<tryAgain || now<restUntil[team] || now-since<9u*TickRate || state.tick<36u*TickRate)return;
    tryAgain=now+TickRate;
    // Require a sustained hold or a contact. Save the long approach and
    // five-second fuse for times when it can still affect the result.
    if(now>=sightUntil[team] && now-since<17u*TickRate)return;
    if(state.clock>6.3 && SendPlane(match,team))return;
    if(state.clock>11.2)SendSapper(match,team);
}

void HouseTrial::Withdraw(Match& match)
{
    // Run for cover on a friendly order, an audible fuse or the sound of
    // an incoming aircraft. Never consult which bombs will hit or miss.
    const bool charge=target.source==Source::Charge;
    const auto at=target.order;
    const bool barrage=IsBarrage(target.source);
    const double radius=charge?6.45:barrage?ScatterRadius(target.source)+1.5:target.source==Source::Pass?10.7:8.6;
    for(int i=0;i<Players;++i)
    {
        const auto& p=match.state.men[i];
        if(!Computer(match,i) || !p.Alive() || warned[i]==uint32_t(orders))continue;
        const bool friendly=Team(i)==Team(author);
        const auto d=std::sqrt((p.pos-at).FlatSq());
        if(!friendly && elapsed<-(charge?200:target.source==Source::Artillery?145:barrage?90:134))continue;
        if(elapsed>(barrage?target.LastImpact()-12:12) || d>radius+.7)continue;
        // A roof is safer than crossing the open yard in a barrage.
        if(barrage && !match.field.scene.Clear(p.Eye(),p.Eye()+Up*15.))continue;
        auto& brain=match.crew[i];
        Vec safe=p.pos;
        double best=-1.e9;
        for(int j=0;j<22;++j)
        {
            const auto site=p.pos+Direction((p.pos-at).Heading()+j*2.4)*(j%2?radius:radius*.81);
            const int id=match.field.walk.Find(site,1.75,match.field.walk.Largest);
            if(id<0)continue;
            const auto q=match.field.walk.nodes[id].p;
            const auto dist=std::sqrt((q-at).FlatSq());
            if(dist<d+.86)continue;
            const double score=std::min(dist,radius+1.)-.34*(q-p.pos).Length()+
                (match.field.floor.Path(p.pos,q)?5.:0.)+(!match.field.scene.Clear(q+Up,at+Up*.1)?1.1:0.);
            if(score>best){best=score;safe=q;}
        }
        if(best< -1.e6)continue;
        brain.shelter=safe;
        brain.dodge=std::max(.21,-Seconds()+1.09+(barrage?target.LastImpact()*TickTime:0.));
        brain.decision=brain.think=0.;
        warned[i]=orders;
    }
}
}
