#include "Play/Match.h"

namespace Volga::Play
{
namespace
{
bool Sighted(const Arena& field,const Round& game,Vec from,Vec to)
{
    return !Obscured(from,to,game) && field.scene.Clear(from,to);
}
Vec Watch(const Man& target)
{
    return target.pos+Up*(target.Eyes()*.758)+Direction(target.yaw)*(.078+.116*target.Down());
}
// Seconds of clear exposure. A small, still silhouette crossing the edge
// of vision should be easy to miss. A sustained look should still find it.
double RecognitionTime(const Man& me,const Man& foe,double distance,double dot,double cover)
{
    const double base=.135+.00064*Square(distance);
    const double edge=1.+1.12*Smooth(.045,.53,1.-dot);
    const double profile=foe.Down()?2.42:foe.Low()?1.46:1.;
    const double movement=1.-.49*Smooth(.25,4.36,std::sqrt(foe.velocity.FlatSq()));
    const double flash=.30+.70*Smooth(.26,.65,foe.lastShot);
    const double read=me.running?1.23:1.-.21*me.aim*Smooth(.84,.99,dot);
    return base*edge*profile*cover*std::min(movement,flash)*read*(1.+.85*me.suppressed);
}
Vec SafeSpot(const Arena& field,Vec me,Vec threat,int bias,bool flee)
{
    double best=-1.e8;
    Vec safest=me;
    const auto face=Unit((threat-me).Flat()),side=face.Right()*bias;
    for(int j=0;j<28;++j)
    {
        const double angle=Pi*j*.387;
        const double r=1.46+(j%5)*1.061+(flee?2.32:.0);
        Vec q=me+(side*std::sin(angle)+face*std::cos(angle))*r;
        int id=field.walk.Find(q,1.378,field.walk.Largest);
        if(id<0) continue;
        q=field.walk.nodes[id].p;
        if(Protected(field,q,6.12)) continue;
        const auto delta=q-me;
        const bool hidden=!field.scene.Clear(q+Up*1.047,threat);
        double score=hidden?8.:0.;
        if(flee) score+=(q-threat).Length()*1.56;
        else score+=.845*delta.Dot(side)-.41*delta.Dot(face);
        score-=delta.Length()*.656;
        if(score<=best || !field.floor.Path(me,q)) continue;
        best=score;
        safest=q;
    }
    return safest;
}
bool ThrowArc(const Arena& map,const Round& state,int i,Vec landing,double& pitch)
{
    const Man& p=state.men[i];
    const Vec delta=landing-p.Eye();
    const double distance=std::sqrt(delta.FlatSq());
    if(distance<8.11 || distance>22.64) return false;
    // Aim for a first bounce short of the last visible position. Check
    // parapets, friendly feet and ceilings before committing a grenade.
    const double time=(distance-3.17)/14.73;
    pitch=std::atan2(delta.z+4.905*time*time-2.042*time,distance-3.17)-.103;
    Vec v=Direction(delta.Heading(),pitch+.103)*15.37+Up*2.042;
    Vec start=p.Eye();
    for(int j=1;j<=13;++j)
    {
        const double t=time*j/13.;
        const Vec b=p.Eye()+v*t-Up*(4.905*t*t);
        if((b-p.Eye()).Sq()<Square(distance-4.17) && !map.scene.Clear(start,b)) return false;
        start=b;
    }
    for(int j=Team(i);j<Players;j+=2)
        if(state.men[j].Alive() && (state.men[j].pos-landing).Sq()<Square(5.67)) return false;
    return true;
}
Vec Assignment(int i,const Arena& field,const Round& state,const Brain& brain)
{
    const auto& area=field.Info();
    const auto& p=state.men[i];
    const int team=Team(i);
    const int carrier=state.carrier;
    const auto& side=state.teams[team];
    Vec goal=state.bag;
    if(carrier==i) return area.Desk(team);
    if(carrier>=0)
    {
        if(Team(carrier)==team)
        {
            const auto home=area.Desk(team);
            const auto back=Unit((state.bag-home).Flat());
            // One shoulder guard and one runner ahead of the courier.
            const double depth=Class(i)==Gunner?4.5:-3.42;
            goal=state.bag+back*depth+back.Right()*(brain.side*2.44);
            if((home-state.bag).Sq()<Square(8.)) goal=home+back.Right()*(brain.side*4.);
        }
        else
        {
            // Never consult the hidden carrier position. Intercept the
            // last intercepted signal or guard the enemy filing desk.
            const auto desk=area.Desk(1-team);
            goal=desk;
            if(side.trace.duration>0. || side.trace.author==-2)
            {
                const auto toHome=desk-side.trace.pos;
                const double ahead=Class(i)==Gunner?11.:Class(i)==Leader?6.14:3.;
                if(toHome.Sq()>Square(ahead+1.)) goal=side.trace.pos+Unit(toHome)*ahead;
            }
            if(brain.quarry==carrier && brain.memory>0.) goal=brain.seen;
        }
    }
    else if((p.pos-goal).FlatSq()>Square(13.) && brain.task==0 && Class(i)!=Rifle)
    {
        const Vec heading=Unit((goal-p.pos).Flat());
        const double reach=Class(i)==Leader?4.379:6.721;
        Vec flank=goal+heading.Right()*(brain.side*reach)-heading*3.79;
        const int nearId=field.walk.Find(flank,3.73,field.walk.Largest);
        if(nearId>=0) return field.walk.nodes[nearId].p;
    }
    if(side.ping.duration>4.8 && Class(i)==Gunner && (p.pos-side.ping.pos).Sq()<Square(22.) &&
        (p.pos-goal).Sq()>Square(6.)) goal=side.ping.pos-Up*.77;
    const int nearest=field.walk.Find(goal,4.,field.walk.Largest);
    if(nearest>=0 && (field.walk.nodes[nearest].p-goal).Sq()>.196) goal=field.walk.nodes[nearest].p;
    return goal;
}
}
void Brain::Reset(uint32_t seed,int slot)
{
    *this=Brain{};
    dice.seed=(seed^(uint32_t(slot+18)*2246822519u))|1u;
    vision.seed=(dice.seed^0x34db661au)|1u;
    handling.seed=(dice.seed^0xec5f1313u)|1u;
    scan=dice.Range(.011,.109);
    deploy=dice.Range(1.2,2.21);
    spare=dice.Range(3.,7.);
    side=(Class(slot)==Gunner?1:-1)*(seed&32u?1:-1);
    patience=dice.Range(.02,.169);
}
void Brain::Hear(Vec point,int source,int slot,const Round& game,double reach)
{
    if(!game.men[slot].Alive() || source<0 || Team(slot)==Team(source)) return;
    const auto dist=(game.men[slot].pos-point).Length();
    if(dist>reach || (memory>0. && visible)) return;
    // Repeated rounds from one burst must not restart the orientation delay.
    if(shotNoise<=0.)orient=vision.Range(.123,.231);
    shotNoise=dice.Range(.79,1.444);
    noise=point+Direction(dice.Unit()*Pi*2.)*dice.Range(.76,1.69+.09*dist);
    noise.z+=1.12;
}
void Brain::Scan(int i,const Round& game,const Arena& field)
{
    const int team=Team(i);
    const auto& me=game.men[i];
    const auto& squad=game.teams[team];
    const Vec eye=me.Eye();
    scan=vision.Range(.092,.145);
    const double elapsed=scanAge;
    scanAge=0.;
    const auto facing=Direction(me.yaw,me.pitch);
    double best=-1.e9;
    int select=-1;
    bool familiar=false;
    Vec look{},velocity{};
    for(int j=1-team;j<Players;j+=2)
    {
        const auto& foe=game.men[j];
        // Forget any interrupted exposure. Only the last confirmed
        // location survives cover, smoke or leaving the field of view.
        auto& glimpse=attention[j];
        const double prior=glimpse.life==foe.spawn?glimpse.progress:0.;
        glimpse.progress=0.;
        if(!foe.Alive() || game.InHome(j) || foe.Safe())continue;
        const Vec spot=Watch(foe);
        const auto delta=spot-eye;
        const double d=delta.Length();
        if(d>59.6)continue;
        const double dot=Unit(delta).Dot(facing);
        if(dot<.46+.15*me.aim)
        {
            if(d<7.6 && foe.velocity.FlatSq()>.872 && !foe.Down() && shotNoise<=0.)
                Hear(foe.pos,j,i,game,foe.running?8.:4.65);
            continue;
        }
        Vec sample=spot;
        double coverFactor=1.;
        if(!Sighted(field,game,eye,sample))
        {
            sample=foe.Eye()-Up*.046;
            if(!Sighted(field,game,eye,sample))continue;
            coverFactor=1.83;
        }
        else if(prior<1. && !foe.Down() && !Sighted(field,game,eye,foe.pos+Up*(foe.Eyes()*.47)))
            coverFactor=1.28;
        const bool known=j==quarry && quarryLife==foe.spawn && memory>1.12 &&
            (sample-seen).Sq()<Square(2.14) && dot>.88;
        if(prior<1.)
        {
            // Count no more than half a scan on first exposure. Vary
            // the threshold once per glimpse, never once per frame.
            if(prior<=0.)glimpse.scale=vision.Range(.79,1.23);
            const double need=RecognitionTime(me,foe,d,dot,coverFactor)*glimpse.scale*(known?.26:1.);
            const double observed=prior>0.?elapsed:std::min(.06,elapsed*.5);
            glimpse.life=foe.spawn;
            glimpse.progress=std::min(1.,prior+observed/std::max(.107,need));
            if(glimpse.progress<1.)continue;
        }
        else glimpse.progress=1.;
        const double score=7.*dot-d*.46+(j==game.carrier?17.:0.)+
            (j==quarry && memory>0.?6.8:.0)+(foe.lastShot<.42?2.:.0);
        if(score<best)continue;
        best=score;select=j;look=sample;velocity=foe.velocity;familiar=known;
    }
    const bool held=visible && select>=0 && select==quarry && quarryLife==game.men[select].spawn;
    visible=select>=0;
    if(visible)
    {
        if(!held)
        {
            // Recognition permits turning. A fresh sight picture is
            // still required even on a quick return to the same window.
            reaction=(familiar?vision.Range(.221,.344):
                vision.Range(.334,.507)+.0026*(look-eye).Length()+(me.running?.11:0.))
                +.18*me.suppressed;
            tracking=0.;
            burst=rest=0.;
            if(squad.ping.duration<1.71 && Class(i)==Leader && dice.Unit()<.44) recent=.77;
        }
        quarry=select;
        quarryLife=game.men[select].spawn;
        seen=look;
        lead=velocity*Clamp(dice.Range(-.127,.047),-.12,.043);
        memory=2.56;
        if(!burst || dice.Unit()<.19)
        {
            const double distance=(look-eye).Length();
            // First bursts are less settled. Give deliberate rifles a
            // long-range advantage once the shooter has tracked the target.
            const double settle=Smooth(.18,1.26,tracking);
            const double bias=(.208+distance*(Class(i)==Rifle?.0108:.0156))*(1.-.32*settle);
            errX=dice.Range(-bias,bias);
            errY=dice.Range(-.70*bias,.45*bias);
        }
    }
    else if(memory<=0.)quarry=-1;
}
Input Brain::Decide(int i,const Round& game,const Arena& field,const Vec* rally)
{
    const int team=Team(i);
    const auto& me=game.men[i];
    const auto& squad=game.teams[team];
    const auto& enemy=game.teams[1-team];
    const auto& area=field.Info();
    const Vec here=me.pos,eye=me.Eye();
    const bool carrying=game.carrier==i;
    const auto tick=[](double& q){q=Approach(q,0.,TickTime);};
    tick(scan);tick(memory);tick(shotNoise);tick(reaction);tick(think);
    tick(burst);tick(rest);tick(decision);tick(deploy);tick(duck);tick(dodge);
    tick(spare);tick(recent);tick(patience);tick(orient);
    tick(recovery);tick(brace);
    // Read the same impacts and passing rounds that drive the human
    // suppression effects. A burst can spoil aim repeatedly, but passing
    // rounds alone cannot keep restarting a hard lock on the trigger.
    const bool hurt=me.lastHit<TickTime*.5;
    const bool pinned=me.suppressed>=.39 && me.suppressed>pressure+.05 && brace<=0.;
    pressure=me.suppressed;
    shake=Approach(shake,0.,TickTime*.76);
    if(hurt || pinned)
    {
        const double pause=hurt?handling.Range(.34,.5)+.16*pressure:handling.Range(.23,.37);
        recovery=std::max(recovery,pause);
        brace=hurt?1.11:1.48;
        shake=hurt?1.:.72;
        drift=(handling.Unit()<.5?-1.:1.)*handling.Range(.69,1.13);
        burst=0.;
        tracking=0.;
        // Reconsider cover now instead of finishing a long move first.
        if(duck<=0.)decision=0.;
    }
    correction+=.225*(me.pitchKick-correction);
    Input cmd;
    cmd.yaw=me.yaw;cmd.pitch=me.pitch;
    if(patience>0.) return cmd;
    const bool inBase=game.InHome(i);
    scanAge+=TickTime;
    if(scan<=0.)
    {
        Scan(i,game,field);
        const auto& order=enemy.call;
        if(order.kind==BarrageCall && order.delay>0. && order.delay<4.2 && (here-order.target).Sq()<Square(10.5))
        {
            shelter=SafeSpot(field,here,order.target+Up*1.1,side,true);
            dodge=1.742;
        }
        for(const auto& g:game.charges)
        {
            if(g.time<=.16 || g.time>2.62 || (here-g.pos).Sq()>Square(6.51) ||
                (g.owner!=i && Team(g.owner)==team) || !field.scene.Clear(eye,g.pos))continue;
            shelter=SafeSpot(field,here,g.pos,side,true);
            dodge=1.716;
        }
    }
    const auto gun=Gun(i,me.kit);
    const bool armed=me.kit<=Secondary;
    const bool dry=armed && me.ammo[me.kit]==0;
    const auto& weapon=Weapons[gun];
    const auto reach=(eye-seen).Length();
    if((dry || (armed && !visible && me.lastShot>1.284 && me.ammo[me.kit]*2<weapon.clip)) &&
        !me.load && !me.change && me.aid<=0.)
    {
        if(dry && me.kit==Primary && (me.reserve[0]==0 || (visible && reach<12.)) && me.ammo[1])
            cmd.tap|=BringSidearm;
        else if(me.reserve[me.kit]>0) cmd.tap|=LoadPress;
        else if(me.kit==Secondary && me.ammo[0]>0) cmd.tap|=BringPrimary;
    }
    else if(me.kit==Secondary && !visible && me.reserve[0]>0 && !me.load && !me.change) cmd.tap|=BringPrimary;
    if((me.lastHit<.14 || (pinned && !me.Down()) || (visible && (dry||me.load>.51))) && duck<=0. && !carrying && !inBase)
    {
        cover=SafeSpot(field,here,visible?seen:shotNoise?noise:here+Direction(me.yaw)*8.,side,false);
        duck=dice.Range(.947,1.561);
    }
    if(decision<=0.)
    {
        auto chosen=rally?*rally:Assignment(i,field,game,*this);
        if(!rally && (chosen-here).Sq()<Square(2.32) && task==0){task=1;chosen=Assignment(i,field,game,*this);}
        if(duck>0. && !carrying) chosen=cover;
        if(dodge>0.) chosen=shelter;
        const bool shifted=(chosen-goal).Sq()>Square(1.16);
        decision=.198+dice.Range(0.,.116);
        if(shifted || way.steps.empty() || node>=way.steps.size() || stuck>.613 || think<=0.)
        {
            think=dice.Range(1.574,2.62);
            goal=chosen;
            std::array<Avoid,5> avoid{};
            avoid[0]={area.Home(1-team),HomeRadius+1.36,21.};
            if(memory && (carrying||duck>0.)) avoid[1]={seen,6.916,1.18};
            int n=2;
            for(int j=team;j<Players;j+=2) if(j!=i && game.men[j].Alive())
                avoid[n++]={game.men[j].pos,1.77,.63};
            if(stuck>.613)
            {
                avoid[4]={here+Direction(me.yaw)*.797,1.548,1.97};
                stuck=0.;side=-side;
            }
            way=field.walk.Route(field.floor,here,goal,avoid);
            node=0;
        }
    }
    auto index=node;
    while(index<way.steps.size() && (way.steps[index]-here).FlatSq()<Square(.36)) ++index;
    node=index;
    Vec aimPoint=goal;
    if(index<way.steps.size()) aimPoint=way.steps[index];
    else if(!way.found && field.walk.Find(goal,3.43,field.walk.Largest)<0) aimPoint=area.Desk(team);
    auto travel=Unit((aimPoint-here).Flat()).Flat();
    const double gap=std::sqrt((aimPoint-here).FlatSq());
    double speed=gap>.163?1.:.0;
    const bool urgent=dodge>0. || (duck>.37 && (cover-here).FlatSq()>Square(.46));
    if((here-previous).FlatSq()<Square(.003) && std::abs(last.forward)+std::abs(last.strafe)>.48
        && !me.Climbing() && !me.load && me.aid<=0.) stuck+=TickTime;
    else stuck=0.;
    previous=here;
    if(stuck>.4 && !visible)
    {
        travel=Unit(travel+travel.Right()*(side*1.13)).Flat();
        if(stuck>.564)cmd.tap|=JumpPress;
    }
    // Move in world space while keeping watch on a corridor, a signal or
    // an observed enemy. Shooting always goes through normal weapon code.
    Vec focus=eye+(gap>.23?travel:Direction(me.yaw))*14.;
    if(gap<.52 && !visible) focus=eye+Direction(me.yaw+.12*side)*9.;
    if(squad.ping.duration>5.4 && !inBase && (squad.ping.pos-here).Sq()<Square(27.)) focus=squad.ping.pos;
    if(shotNoise>0. && orient<=0. && !carrying) focus=noise;
    if(memory>0.) focus=seen;
    if(visible)
    {
        // Keep the same point of aim throughout the flinch, then recover
        // gradually. Error is in metres plus an angular component so a
        // pinned shooter at the far window is especially unreliable.
        const double unsteady=std::max(shake,.88*me.suppressed);
        const double sway=unsteady*(.34+.026*reach);
        const double dx=errX+drift*sway;
        const double dy=errY-.105*shake-.09*unsteady;
        focus=seen+lead+Direction(me.yaw).Right()*dx+Up*dy;
        if(!urgent && !carrying && !inBase && armed && !dry && !me.load)
        {
            // Coming out of a shell hole, keep gaining elevation. Crawling
            // sideways along the rim can leave only a sliver to shoot at.
            const bool ascending=rally && here.z<-.15 && !me.Down() && gap>.22;
            speed=ascending?.49:reach<9.?.42:.067;
            if(!ascending && reach<13.)travel=Direction(me.yaw).Right()*side;
            if(recovery<=.19)cmd.held|=AimIn;
            if(reach>13. && Class(i)==Rifle && !recovery && pressure<.28)cmd.held|=Sprint;
        }
    }
    if(duck>0. && !urgent && !inBase && !carrying) cmd.held|=HoldDuck;
    if((urgent || (!visible && shotNoise<=0. && gap>.87)) && !carrying && !me.load) cmd.held|=Sprint;
    if(me.hp<56 && me.dressing && !visible && !urgent && me.lastHit>.48 && !carrying && !inBase)
    {
        speed=0.;
        cmd.held=HoldDuck|Dress;
    }
    // Leaders only order a fire mission against an observed position.
    // A smoke call covers the approach or screens a retreat.
    if(Class(i)==Leader && !inBase && !carrying && !me.load && !me.change)
    {
        if(deploy<=0. && !squad.wire.Exists() && squad.wire.lock<=0. && !visible &&
            (here-area.Home(team)).FlatSq()>Square(14.31) && (here-area.Desk(1-team)).FlatSq()>Square(9.63))
        {
            cmd.tap|=RelayPress;
            deploy=dice.Range(1.181,1.96);
        }
        if(me.kit>=SmokeCall)
        {
            if(memory)focus=seen-Up*.971;
            if(!memory || spare<1.71) cmd.tap|=BringPrimary;
        }
        else if(visible && reach>12. && squad.call.cool<=0. && spare<=0. && !urgent &&
            squad.bank>=35 && dice.Unit()<.15)
        {
            Impact sky{22.};
            const bool open=!field.scene.Ray(seen,Up,sky);
            if(squad.bank>=90 && !squad.mortarSpent && open && !Protected(field,seen,13.)) cmd.tap|=BringBarrage;
            else if(me.lastHit<1. || me.suppressed>.33 || game.carrier>=0) cmd.tap|=BringSmoke;
            spare=dice.Range(5.,8.52);
        }
    }
    const bool attemptFrag=Class(i)!=Leader && me.ammo[Bomb] && spare<=0. && !me.load &&
        !urgent && !carrying && !inBase && memory>0. && !visible && !me.change && armed;
    if(attemptFrag)
    {
        double a=0.;
        if(ThrowArc(field,game,i,seen-Up*.932,a) && dice.Unit()<.65)
        {
            cmd.tap|=BringFrag;
            throwTime=.86;
            sweep=a;
            watch=seen;
        }
        spare=dice.Range(6.67,10.22);
    }
    double yaw=(focus-eye).Heading();
    double pitch=Clamp((focus-eye).Elevation(),-.89,.83);
    if(me.kit==Bomb)
    {
        yaw=(watch-eye).Heading();pitch=sweep;
        tick(throwTime);
        if(throwTime>0.) cmd.held|=HoldTrigger;
        else if(me.throwing) cmd.tap|=ReleaseThrow;
        else if(!me.change) cmd.tap|=BringPrimary;
        speed=.117;
    }
    const double angle=Wrap(yaw-me.yaw);
    if(visible && !recovery)tracking+=TickTime*(1.-.51*pressure);
    // Ease back toward the chest during a burst. The sight's recoil and
    // weapon scatter are still computed for every shot by the weapon.
    if(armed && visible)pitch-=.72*correction;
    const double ease=visible?(.24+.76*Smooth(0.,.231,tracking))*(1.-.32*pressure):1.;
    const double turn=TickTime*(me.aim>.6?2.37:4.38)*ease;
    cmd.yaw=Wrap(me.yaw+Clamp(angle,-turn,turn));
    cmd.pitch=Approach(me.pitch,pitch,TickTime*2.31*ease);
    const bool aligned=std::abs(angle)<.084 && std::abs(pitch-me.pitch)<.059;
    if(aligned && recent>0. && visible){cmd.tap|=MarkPress;recent=0.;}
    if(aligned && !inBase && me.kit>=SmokeCall && !me.change)
    {
        if(spare>2.43) cmd.tap|=FirePress;
        spare=1.1;
    }
    if(aligned && visible && !inBase && !me.load && armed && !me.change && !dry &&
        reaction<=0. && recovery<=0. && rest<=0. && !urgent)
    {
        if(!burst)
        {
            burst=weapon.automatic?dice.Range(.211,.456)*(1.-.38*pressure):.071;
        }
        cmd.held|=HoldTrigger;
        if(me.cooldown<=0. && !cmd.Down(Dress)) cmd.tap|=FirePress;
        if(burst<=TickTime)
        {
            rest=dice.Range(.289,.571)+.16*pressure;
            burst=0.;
        }
    }
    if(visible && !me.load && me.ammo[0]==0 && me.ammo[1]==0) speed=1.;
    const auto d=Direction(cmd.yaw);
    cmd.forward=travel.Dot(d)*speed;
    cmd.strafe=travel.Dot(d.Right())*speed;
    if(cmd.forward<.51 && !cmd.Down(AimIn)) cmd.held&=uint16_t(~Sprint);
    last=cmd;
    return cmd;
}
}
