#include "Desk/FieldScene.h"
#include "Art/Loadout.h"
#include "ProceduralMeshComponent.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
void FInventory::Init(AWorksSite& Site,int Slot)
{
    auto Piece=[&](const Mesh& m)->UProceduralMeshComponent*
    {
        if(m.indices.empty())return nullptr;
        auto* Part=Site.MakePiece(Site,m);
        Part->SetOnlyOwnerSee(false);
        Part->SetCastShadow(false);
        return Part;
    };
    for(int index=0;index<2;++index)
    {
        int id=Gun(Slot,index);
        auto& gun=Guns[index];
        gun.Base=Piece(Gear::Body(id,true));
        gun.Slide=Piece(Gear::Action(id));
        gun.Magazine=Piece(Gear::Magazine(id,true));
        gun.Left=Piece(Gear::SupportHand(id,Team(Slot)));
    }
    Frag=Piece(Team(Slot)?Grenade(true):StickGrenade(true));
    Hand=Piece(ThrowingHand(Team(Slot)));
    Release=Piece(ThrowingHand(Team(Slot),true));
    if(Class(Slot)==Leader)Chart=Piece(Gear::FieldGlass(Team(Slot)));
}
namespace
{
void Visible(UProceduralMeshComponent* piece,bool show)
{
    if(piece && piece->bHiddenInGame==show)piece->SetHiddenInGame(!show);
}
FTransform Local(const FVector& offset,const FRotator& angle,const FTransform& base,FVector pivot=FVector::ZeroVector)
{
    const auto r=angle.Quaternion();
    return FTransform(r,(offset+pivot-r.RotateVector(pivot))*100.)*base;
}
}
void FInventory::Present(int slot,const Man& p,double time,double dt,FVector eye,FRotator angle,bool show)
{
    const double breathe=time*2.371;
    const int kit=p.kit;
    const int gun=Gun(slot,kit);
    const bool clip=gun==Play::Kar98 || gun==Play::Mosin;
    const bool pistol=kit==Secondary;
    const bool heavy=gun==MG34||gun==Degtyaryov;
    const double progress=p.load<=0.?0.:Clamp(1.-p.load/Weapons[gun].reload);
    const double loading=Smooth(0.,.19,progress)*(1.-Smooth(.78,1.,progress));
    for(int index=0;index<2;++index)
    {
        bool here=show && index==kit && !p.Releasing();
        Visible(Guns[index].Base,here);Visible(Guns[index].Slide,here);
        Visible(Guns[index].Left,here);
        Visible(Guns[index].Magazine,here&&(!clip||(progress>.103&&progress<.756)));
    }
    Visible(Hand,show&&kit==Bomb);
    Visible(Release,show&&p.Releasing());
    Visible(Frag,show&&kit==Bomb);
    Visible(Chart,show&&kit>=SmokeCall);
    if(!show)return;
    const auto damp=[dt](double a,double b,double strength)
    {
        return a+(b-a)*(1.-std::exp(-dt*strength));
    };
    Motion=damp(Motion,p.grounded?Clamp(std::sqrt(p.velocity.FlatSq())/2.984):0.,10.);
    Run=damp(Run,p.running?1.:0.,9.);
    const double next=angle.Yaw;
    const double rotation=FMath::FindDeltaAngleDegrees(Previous,next);
    Previous=next;
    const double tilt=Clamp(rotation/(dt+.006)*.0048,-1.1,1.1);
    Drift=damp(Drift,-tilt,11.);
    Lower=damp(Lower,p.Climbing()||Stowing?1.:p.aid>.0?.86:0.,11.);
    Bob=std::sin(p.stride)*Motion;
    const double step=std::cos(2.*p.stride)*Motion;
    const double change=Smooth(0.,.284,p.change);
    const double lower=.24*change+.089*Run+.38*Lower;
    if(p.Releasing())
    {
        const double t=ThrowFollow-p.arm;
        const double extend=Smooth(0.,.119,t),drop=Smooth(.103,ThrowFollow,t);
        const double start=p.underhand?-.219:-.097;
        const FVector point(.326+.214*extend-.117*drop,.256-.141*extend+.139*drop,
            start+((p.underhand?-.133:-.052)-start)*extend-.357*drop);
        const FRotator offset(14.-27.*extend-21.*drop,-19.+19.*drop,-22.+(p.underhand?39.:-27.)*extend);
        Release->SetWorldTransform(FTransform(angle.Quaternion()*offset.Quaternion(),
            eye+angle.RotateVector(point)*25.,FVector(.25)));
        return;
    }
    if(kit==Bomb)
    {
        const double prep=p.throwing?Smooth(.0,.33,p.arm):0.;
        const bool shortLob=p.underhand;
        const FVector pt((Team(slot)?.426:.472)-.111*prep,.21+.054*prep+.01*Bob,
            -.161+(shortLob?-.039:.056)*prep-lower+.006*step+.002*std::sin(breathe));
        const FRotator offset(-2.+prep*16.,12.-prep*34.,-17.-prep*9.);
        const FTransform place(angle.Quaternion()*offset.Quaternion(),eye+angle.RotateVector(pt)*25.,FVector(.25));
        Frag->SetWorldTransform(place);
        Hand->SetWorldTransform(place);
        return;
    }
    if(kit>=SmokeCall)
    {
        if(Chart)
        {
            const FVector point(.431,.143+.0082*Bob,-.189-lower+.008*step);
            Chart->SetWorldTransform(FTransform(angle.Quaternion()*FRotator(18.,-13.,-6.).Quaternion(),
                eye+angle.RotateVector(point)*23.,FVector(.23)));
        }
        return;
    }
    const auto& spec=Gear::Models[gun];
    const auto& parts=Guns[kit];
    const double aim=Smooth(.0,1.,p.aim);
    const double free=1.-aim;
    const double kick=(1.-Smooth(.012,.168,p.lastShot))*(p.Down()?.49:1.);
    const double slide=Smooth(.044,.258,p.lastShot)*(1.-Smooth(.457,.835,p.lastShot));
    const double work=clip?slide:0.;
    const double peep=clip?.0:pistol?.241:heavy?.043:.057;
    const double shoulder=peep+free*(pistol?.0:.02);
    const double offsetX=shoulder-.041*kick-.053*loading+.031*work;
    const double offsetY=(pistol?.156:heavy?.241:.203)*free+.011*Bob*free+.0062*Drift*free-.046*loading;
    const double offsetZ=-spec.axis+(-.165+spec.axis+.008*step+.0024*std::sin(breathe))*free
        -.056*loading-lower+.009*kick-.031*work;
    const auto direction=FRotator(-2.16*free-11.7*Run+5.4*loading-24.*Lower+kick*(pistol?4.2:2.6)-2.*work,
        (-9.3+Drift+.55*Bob)*free-16.*Run-6.*loading-4.*work,-13.*Run-(pistol?31.:21.)*loading+4.*work);
    const double scale=heavy?.189:pistol?.284:.225;
    const FTransform base(angle.Quaternion()*direction.Quaternion(),
        eye+angle.RotateVector({offsetX,offsetY,offsetZ})*(100.*scale),FVector(scale));
    parts.Base->SetWorldTransform(base);
    if(parts.Slide)
    {
        if(clip)
        {
            const double turn=FMath::Max(Smooth(.065,.166,p.lastShot)*(1.-Smooth(.741,.929,p.lastShot)),loading);
            const double pull=FMath::Max(slide,Smooth(.037,.235,progress)*(1.-Smooth(.727,.871,progress)));
            parts.Slide->SetWorldTransform(Local({-.101*pull,0.,0.},FRotator(0.,0.,(gun==Kar98?-74.:-62.)*turn),base));
        }
        else
        {
            const double travel=(1.-Smooth(0.,.087,p.lastShot))+(pistol && p.ammo[1]<=0?1.:0.);
            parts.Slide->SetWorldTransform(Local({-(pistol?.047:.091)*Clamp(travel),0.,0.},FRotator::ZeroRotator,base));
        }
    }
    const double release=Smooth(.146,.388,progress)-Smooth(.427,.673,progress);
    const double reach=Smooth(.09,.204,progress)-Smooth(.691,.89,progress);
    FVector displacement(0.,0.,0.);
    FRotator turn=FRotator::ZeroRotator;
    if(clip)
    {
        displacement={.0,.197*(1.-reach),.29*(1.-reach)-.086*Smooth(.312,.567,progress)+.235*Smooth(.552,.768,progress)};
        turn.Roll=15.*(1.-reach);
    }
    else if(gun==Degtyaryov)
    {
        displacement={.0,-.404*Square(release),.175*release};
        turn.Roll=-36.*release;
    }
    else if(gun==MG34)
    {
        displacement={-.018*release,-.191*release,-.198*release};
        turn.Roll=16.*release;
    }
    else
    {
        displacement={-.048*release,-.071*release,-.299*release};
        turn.Roll=-8.*release;
    }
    if(parts.Magazine && !parts.Magazine->bHiddenInGame)
        parts.Magazine->SetWorldTransform(Local(displacement,turn,base,{spec.feed,0.,0.}));
    if(parts.Left)
    {
        const auto offset=clip?FVector(0.,-.014,-.022)*reach:
            displacement+FVector((spec.feed-spec.hold)*reach,(gun==MG34?-.083:-.015)*reach,(gun==Degtyaryov?.179:-.026)*reach);
        parts.Left->SetWorldTransform(Local(offset,clip?FRotator::ZeroRotator:turn,base,{spec.hold,0.,0.}));
    }
}
}
