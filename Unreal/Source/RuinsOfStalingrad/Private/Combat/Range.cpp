#include "Combat/Range.h"
#include "RuinsMode.h"

namespace Arsenal
{
void FRange::Init(ARuinsWalker& player,uint32 seed)
{
    Player=&player;
    Site=player.Site;
    Company.Init(*Site,seed);
    Gear();
    Fx.Init(*Site);
    UE_LOG(LogTemp,Display,TEXT("FIRING TEST | %d soldiers, %d placement fallbacks, %d shared triangles, %d surfaces"),
        Population,Company.Fallbacks,Company.StaticBudget,Site->ShotSurface->Count());
}
void FRange::Reset(bool shuffle)
{
    if(shuffle) Company.Scatter(*Site,Company.Seed*1664525u+1013904223u,Player->Feet()*.01);
    Company.Reset(Player->bFigures);
    Kit=FKitState();
    Fired=Thrown=Exploded=Down=Bounced=0;
    for(int i=0;i<UE_ARRAY_COUNT(Bombs);++i)
    {
        Bombs[i]=FThrow();
        Grenades.Hide(i);
    }
    Grenades.Flush();
    Fx.Reset();
    Shake=ReportTime=0.;
    Cancel();
    Message(shuffle?TEXT("New positions"):TEXT("Positions restored"));
    Remainder=0.;
}
void FRange::ShowPair(bool show)
{
    Company.ShowPair(show);
}
void FRange::Update(double dt)
{
    if(Player->bMenu||Player->bMap) { Cancel();return; }
    Toast=FMath::Max(0.,Toast-dt);
    ReportTime=FMath::Max(0.,ReportTime-dt);
    Remainder+=FMath::Min(dt,.125);
    int32 steps=0;
    while(Remainder>=PhysicsStep) { Remainder-=PhysicsStep; ++steps; }
    for(int i=0;i<Population;++i)
    {
        auto& person=Company.Men[i];
        if(!person.Visible) continue;
        if(person.Alive())
        {
            person.IdleDt+=dt;
            const double distance=FVector::DistSquared(Player->Feet()*.01,person.Post.Base);
            if(person.SinceHit>1. && person.IdleDt<(distance>625.?1./20.:1./63.)) continue;
            person.Stand(person.IdleDt);
            person.IdleDt=0.;
        }
        else
        {
            if(!person.Moving||!steps) continue;
            for(int k=0;k<steps;++k)
                if(person.StepFall(*Site->ShotSurface))
                    Sound(Fall,.41f,.96f+.01f*(i%7),&person.Pins[FSoldier::Pack].P);
            person.PoseFromPins();
        }
        Company.Sync(i);
    }
    AdvanceBombs(steps);
    Weapon(dt);
    Company.Flush();
    Fx.Advance(dt,Company);
}
}
