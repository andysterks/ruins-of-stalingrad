#include "Combat/Range.h"
#include "Art/Works.h"
#include "MovementStudy.h"
#include "RuinsMode.h"
#include "ProceduralMeshComponent.h"

namespace Arsenal
{
using namespace Volga;
void FRange::View(double dt)
{
    const bool outside=Player->bThirdPerson && Player->Study->bExterior;
    const bool hidden=Player->bMap||Player->bMenu||Player->Stow>.97;
    const auto hide=[&](UProceduralMeshComponent* c,bool value){if(c && c->bHiddenInGame!=value) c->SetHiddenInGame(value);};
    auto* prop=Player->Rifle.Get();
    const bool scoped=Kit.Grenade || hidden || outside;
    hide(prop,scoped);
    hide(Slider,scoped);
    hide(Strip,scoped||!Kit.Reloading||Kit.Load<.37||Kit.Load>1.91);
    hide(Arm,!Kit.Grenade||hidden||outside);
    const bool inHand=Kit.SinceThrow>.65;
    hide(Held,!Kit.Grenade||hidden||outside||!inHand);
    hide(ThirdBomb,!Kit.Grenade||hidden||!outside||!inHand);
    if(hidden) return;
    if(outside)
    {
        hide(Player->Body[LongGun],Kit.Grenade);
        if(Kit.Grenade)
        {
            const auto& grip=Player->Body[Hand+SideCount]->GetComponentTransform();
            ThirdBomb->SetWorldTransform(FTransform(grip.GetRotation(),grip.TransformPosition({2.,-2.,3.})));
        }
        return;
    }
    if(Kit.Grenade)
    {
        const double prep=Kit.Prepared?Smooth(.0,.24,Kit.Held):0.;
        const double follow=1.-Smooth(.034,.36,Kit.SinceThrow);
        const double stow=Smooth(.06,.23,Kit.SinceThrow)-Smooth(.48,.85,Kit.SinceThrow);
        const double bob=std::sin(Player->Gait)*.009*Player->Speed;
        const double cycle=Smooth(0.,.23,Kit.Switch)+Player->Stow;
        FVector point(.403-.134*prep+.148*follow,.224+.03*prep-.117*follow+bob,-.163+.044*prep+
            (Kit.Short?.023:.144)*follow-.32*stow-.25*cycle-Player->Carry*.10+.38*bob+.002*std::sin(Player->Breath*2.8));
        const FRotator tilt(-19.*follow+14.*prep,12.-prep*38.,-18.-21.*follow);
        const FTransform place(Player->Look.Quaternion()*tilt.Quaternion(),
            Player->Eye+Player->Look.RotateVector(point)*24.,FVector(.24));
        Held->SetWorldTransform(place);
        Arm->SetWorldTransform(place);
        return;
    }
    const double lift=Kit.Bolt();
    const double load=Kit.Reloading?Smooth(0.,.409,Kit.Load)*(1.-Smooth(2.03,2.42,Kit.Load)):0.;
    const double kick=Kit.Kick();
    const double carry=Smooth(0.,.23,Kit.Switch);
    auto base=prop->GetComponentTransform();
    const FVector local(-.049*kick-.012*lift+.109*load,-.078*load,-.011*lift+.018*load-.01*kick-.22*carry);
    base.AddToTranslation(Player->Look.RotateVector(local)*22.4);
    base.ConcatenateRotation(Player->Look.Quaternion()*FRotator(2.25*kick+1.26*lift+7.*load,5.7*load,
        -11.*lift-22.*load).Quaternion()*Player->Look.Quaternion().Inverse());
    base.NormalizeRotation();
    prop->SetWorldTransform(base);
    Slider->SetWorldTransform(FTransform(FRotator(0.,0.,-74.*Smooth(0.,.48,lift)).Quaternion(),
        FVector(16.6-8.7*lift,0.,0.))*base);
    if(!Strip->bHiddenInGame)
    {
        const double down=Smooth(.37,.91,Kit.Load);
        const double out=Smooth(1.52,1.91,Kit.Load);
        Strip->SetWorldTransform(FTransform(FRotator(0.,0.,14.*(1.-down)-24.*out).Quaternion(),
            {25.8,15.*(1.-down)+14.*out,3.2+19.*(1.-down)-3.*Smooth(1.,1.34,Kit.Load)+21.*out})*base);
    }
}
}
