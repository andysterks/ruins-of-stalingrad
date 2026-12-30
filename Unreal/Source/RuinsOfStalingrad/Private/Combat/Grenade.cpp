#include "Combat/Range.h"
#include "RuinsMode.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace Arsenal
{
using namespace Volga;
void FRange::StartThrow(bool shortThrow)
{
    if(Kit.Draw(shortThrow)) Sound(Pin,.28f,1.1f);
}
FThrow FRange::Aim(bool shortThrow) const
{
    FThrow g;
    const auto dir=Player->Look.Vector();
    const auto eye=Player->Eye*.01;
    const FVector up=FVector::UpVector;
    const FVector out=Player->Look.RotateVector({.418,.123,shortThrow?-.321:-.11});
    const auto check=FirstContact(eye,out.GetSafeNormal(),out.Size()+.059);
    g.P=eye+out.GetSafeNormal()*FMath::Max(.0,check.Distance-.059);
    g.V=dir*(shortThrow?5.37:13.65)+up*(shortThrow?1.22:1.86)+Player->GetVelocity()*.008;
    g.Fuse=FKitState::Delay;
    return g;
}
void FRange::Throw()
{
    if(!Kit.Release()) return;
    for(auto& g:Bombs)
    {
        if(g.Fuse>0.) continue;
        g=Aim(Kit.Short);
        ++Thrown;
        if(Player->Vault) UGameplayStatics::PlaySound2D(Player,Player->Vault,.19f,1.23f);
        return;
    }
}
void FRange::Flight(FThrow& g,double dt,bool preview)
{
    g.Age+=dt;
    g.Fuse=FMath::Max(.0,g.Fuse-dt);
    if(g.Rest) return;
    constexpr double radius=.042;
    const FVector delta=(g.V-FVector(0.,0.,4.905*dt))*dt;
    const FVector ray=delta.GetSafeNormal();
    const double length=delta.Size();
    g.V.Z-=9.81*dt;
    const auto hit=FirstContact(g.P,ray,length+radius);
    const bool edge=hit.Distance<length+radius;
    FVector normal=hit.Normal;
    g.P+=delta;
    if(edge)
    {
        g.P+=normal*FMath::Max(.0,radius-((delta-ray*hit.Distance)|normal));
    }
    if(edge || Site->ShotSurface->PushOut(g.P,radius,normal))
    {
        const double impact=-(normal|g.V);
        if(impact<=0.) return;
        const bool soft=hit.Target>=0;
        if(impact>.84)
        {
            ++g.Bounces;
            if(!preview)
            {
                ++Bounced;
                Sound(Knock,float(Clamp(impact*.04,.058,.38)),soft?.74f:1.09f,&g.P);
            }
        }
        const double friction=impact>.8?.642:std::exp(-dt*6.3);
        g.V=FVector::VectorPlaneProject(g.V,normal)*friction+
            normal*(impact>.7?impact*(soft?.21:.368):0.);
        if(g.V.SizeSquared()<.025 && normal.Z>.75) { g.V=FVector::ZeroVector;g.Rest=true; }
    }
}
void FRange::DrawArc()
{
    Arc.Reset();
    auto g=Aim(Kit.Short);
    // Sample the actual flight until the first contact. A bounce can
    // still surprise the thrower, especially against sloping ironwork.
    for(int i=0;i<143 && !g.Rest;++i)
    {
        Flight(g,PhysicsStep,true);
        if(i%6==5||g.Bounces) Arc.Add(g.P*100.);
        if(g.Bounces) break;
    }
}
void FRange::AdvanceBombs(int steps)
{
    for(int i=0;i<UE_ARRAY_COUNT(Bombs);++i)
    {
        auto& g=Bombs[i];
        if(g.Fuse<=0.) continue;
        for(int j=0;j<steps && g.Fuse>0.;++j) Flight(g,PhysicsStep,false);
        if(g.Fuse<=0.)
        {
            BlastAt(g.P);
            Grenades.Hide(i);
        }
        else
        {
            const double roll=g.Rest?85.:g.Age*579.;
            Grenades.Set(i,FTransform(FRotator(roll,28.,roll*.27),g.P,FVector(1.)));
        }
    }
    Grenades.Flush();
}
void FRange::BlastAt(FVector point)
{
    ++Exploded;
    Fx.Burst(point);
    Sound(Blast,.89f,.96f+.025f*(Exploded%4),&point);
    Shake=FMath::Max(Shake,Clamp(1.-FVector::Dist(Player->Eye*.01,point)/20.));
    for(int i=0;i<Population;++i)
    {
        auto& person=Company.Men[i];
        double distance=0.,power=0.;
        FVector spot;
        int32 mask=0;
        if(!Company.Expose(*Site->ShotSurface,i,point,distance,power,mask,spot)) continue;
        const bool standing=person.Alive();
        const FVector dir=(spot-point).GetSafeNormal(1.e-8,FVector::UpVector);
        Wet(i,-1,spot,dir,-dir,.6+power*1.36);
        person.Explode(point,distance,power,mask);
        if(!person.Alive() && standing) ++Down;
    }
}
}
