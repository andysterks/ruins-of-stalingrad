#include "Play/Rules.h"

namespace Volga::Play
{
namespace
{
constexpr double Gravity=10.45;
bool Allowed(const Arena& stage,int slot,Vec p)
{
    return (p-stage.Info().Home(1-Team(slot))).FlatSq()>Square(HomeRadius+.42);
}
bool Raise(Man& p,int slot,const Arena& stage,Vec dir)
{
    const auto above=stage.floor.Room(p.pos,StairRise);
    if(above.ceiling-p.pos.z<FullHeight+.38) return false;
    // Find a real landing with room for both boots. Sweep the raised
    // capsule across the entire approach before committing to the climb.
    for(int i=0;i<=13;++i)
    {
        const double step=.424+.089*i;
        auto point=p.pos+dir*step;
        if(!Allowed(stage,slot,point)) break;
        if(stage.floor.Room(point,.05).floor>16.) break;
        auto top=stage.floor.Room(point,1.476,.139).floor;
        const double rise=top-p.pos.z;
        if(rise<.334 || rise>1.461) continue;
        point.z=top;
        if(!stage.floor.CanStand(point,FullHeight,.052)) continue;
        const auto toe=point+dir*.079;
        if(std::abs(stage.floor.Room(toe,.066,.082).floor-point.z)>.127) continue;
        bool clear=true;
        for(int j=0;j<=10;++j)
        {
            Vec q=p.pos+dir*(step*j*.1);
            q.z=top+.081;
            if(!stage.floor.Room(q,.027).fits(q.z,LowHeight)){clear=false;break;}
        }
        if(!clear || above.ceiling<point.z+LowHeight+.071) continue;
        p.climbLength=.385+rise*.227;
        p.climb=0.;
        p.climbFrom=p.pos;
        p.climbTo=point;
        p.velocity={};
        p.grounded=false;
        p.running=false;
        p.change=std::max(p.change,p.climbLength+.079);
        return true;
    }
    return false;
}
void Slide(Man& p,int slot,const Arena& stage,Vec delta)
{
    const auto move=[&](Vec d) {
        auto q=p.pos+d;
        if(!Allowed(stage,slot,q)) return false;
        auto space=stage.floor.Room(q,p.grounded?StairRise:.044);
        if(!space.fits(q.z,p.height)) return false;
        if(space.floor>q.z) q.z=space.floor;
        p.pos=q;
        return true;
    };
    if(delta.FlatSq()<1.e-15 || move(delta)) return;
    if(!move({delta.x,0.,0.})) p.velocity.x=0.;
    if(!move({0.,delta.y,0.})) p.velocity.y=0.;
}
}
void Locomotion(Man& p,int slot,const Arena& stage,const Input& cmd,bool carrying)
{
    if(!p.Alive()) return;
    p.yaw=Wrap(cmd.yaw);
    p.pitch=Clamp(cmd.pitch,-1.492,1.492);
    if(p.Climbing())
    {
        p.climb+=TickTime;
        const double t=Clamp(p.climb/p.climbLength);
        const double amount=Smooth(.35,1.,t);
        p.pos=p.climbFrom+(p.climbTo-p.climbFrom)*amount;
        p.pos.z=p.climbFrom.z+(p.climbTo.z-p.climbFrom.z)*Smooth(0.,.61,t)+.14*std::sin(Pi*t);
        p.height=FullHeight-.565*std::sin(Pi*t);
        if(t>=1.)
        {
            p.pos=p.climbTo;
            p.grounded=true;
            p.climb=p.climbLength=0.;
        }
        return;
    }
    if(cmd.Press(ToggleProne))
    {
        p.flat=!p.flat;
        p.duck=false;
    }
    if(cmd.Press(ToggleLow))
    {
        p.duck=!p.duck||p.flat;
        p.flat=false;
    }
    const bool steadyAim=p.kit<=Secondary && cmd.Down(AimIn);
    const bool rush=cmd.Down(Sprint) && !steadyAim && !cmd.Down(Dress) &&
        !cmd.Down(HoldTrigger) && !p.fireGrace && !p.throwing && !cmd.Down(ShortLob);
    if(rush){p.duck=false;p.flat=false;}
    const bool rise=cmd.Press(JumpPress) && p.stance!=Upright;
    if(rise){p.flat=false;p.duck=false;}
    const auto room=stage.floor.Room(p.pos,StairRise);
    const int want=p.flat?Prone:((cmd.Down(HoldDuck)&&!rush)||p.duck)?Crouched:Upright;
    p.stance=want;
    if(!room.fits(p.pos.z,FullHeight)) p.stance=std::max(p.stance,int(Crouched));
    if(!room.fits(p.pos.z,LowHeight)) p.stance=Prone;
    const double desired=p.Down()?FlatHeight:p.Low()?LowHeight:FullHeight;
    p.height=Approach(p.height,desired,TickTime*(desired<p.height?3.66:3.18));
    p.running=rush&&p.stance==Upright && p.height>1.486 && cmd.forward>.4 && !carrying;
    const double tilt=(p.running || p.Down())?0.:double(cmd.Down(LeanRight))-double(cmd.Down(LeanLeft));
    p.lean=Approach(p.lean,tilt,8.01*TickTime);
    p.leanRoom=0.;
    p.nose=.08+.275*Clamp((LowHeight-p.height)/(LowHeight-FlatHeight));
    if(p.nose>.19)
    {
        Impact front{p.nose+.103};
        stage.scene.Ray(p.pos+Up*p.Eyes(),Direction(p.yaw),front);
        p.nose=Clamp(front.range-.103,0.,p.nose);
    }
    if(std::abs(p.lean)>.001)
    {
        Vec lateral=Direction(p.yaw).Right()*(p.lean>0.?1.:-1.);
        Impact hit{.471};
        stage.scene.Ray(p.Eye(),lateral,hit);
        p.leanRoom=Clamp((hit.range-.132)/.336);
    }
    const double advance=Clamp(cmd.forward,-1.,1.),side=Clamp(cmd.strafe,-1.,1.);
    const Vec f=Direction(p.yaw);
    Vec wish=f*advance+f.Right()*side;
    if(wish.Sq()>1.) wish=Unit(wish);
    const int gun=Gun(slot,p.kit);
    const double limit=p.Down()?.811:p.Low()?1.537:p.running?4.431:advance<-.05?2.24:2.821;
    const double maxPace=limit*Weapons[gun].scale*(1.-.432*p.aim)*(1.-.147*std::abs(p.lean))*
        (p.aid>.0?.335:1.)*(p.load>0.?.85:1.);
    wish=wish*maxPace;
    const double accel=TickTime*(p.grounded?(wish.FlatSq()>.01?13.2:18.4):3.8);
    const Vec change=wish-p.velocity.Flat();
    p.velocity+=change.FlatSq()>accel*accel?Unit(change)*accel:change;
    if(!rise && cmd.Press(JumpPress) && p.grounded && p.stance==Upright && !p.throwing)
    {
        if(advance>.04 && Raise(p,slot,stage,f)) return;
        if(room.ceiling-p.pos.z>p.height+.095)
        {
            p.velocity.z=3.428;
            p.grounded=false;
        }
    }
    const Vec before=p.pos;
    Slide(p,slot,stage,p.velocity.Flat()*TickTime);
    const auto under=stage.floor.Room(p.pos,p.grounded?StairRise:.002);
    p.velocity.z-=Gravity*TickTime;
    double up=p.pos.z+p.velocity.z*TickTime;
    if(p.velocity.z>0. && up+p.height>under.ceiling)
    {
        up=under.ceiling-p.height;
        p.velocity.z=0.;
    }
    if(up<=under.floor+(p.grounded?.277:.0) && p.velocity.z<=0.)
    {
        p.pos.z=under.floor;
        p.velocity.z=0.;
        p.grounded=true;
    }
    else {p.pos.z=up;p.grounded=false;}
    if(p.grounded)
    {
        const double length=p.Down()?.453:p.Low()?.528:(p.running?.922:.713);
        p.stride=Wrap(p.stride+std::sqrt((p.pos-before).FlatSq())*Pi/length);
    }
}
}
