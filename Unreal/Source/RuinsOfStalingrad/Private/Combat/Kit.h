#pragma once
#include "Meters.h"

namespace Arsenal
{
// Weapon state deliberately has no dependency on the mesh, HUD, camera,
// audio mixer or frame rate. Only release starts a grenade's fuse.
struct FKitState
{
    static constexpr int Capacity=5;
    static constexpr double Interval=1.06,LoadTime=2.42,Delay=3.12;
    int Rounds=Capacity;
    bool Grenade=false,Prepared=false,Short=false,Reloading=false;
    double SinceShot=8.,SinceThrow=8.,Load=0.,Switch=0.,Held=0.;
    void Advance(double dt)
    {
        SinceShot+=dt;
        SinceThrow+=dt;
        Switch=Volga::Approach(Switch,0.,dt);
        if(Prepared) Held+=dt;
        if(Reloading)
        {
            Load+=dt;
            if(Load>=LoadTime)
            {
                Rounds=Capacity;
                Reloading=false;
                Load=0.;
            }
        }
    }
    bool Select()
    {
        if(Switch>0.) return false;
        Grenade=!Grenade;
        Prepared=Reloading=false;
        Held=Load=0.;
        Switch=.23;
        return true;
    }
    bool Fire()
    {
        if(Grenade||Switch>0.||Reloading||Rounds==0||SinceShot<Interval) return false;
        --Rounds;
        SinceShot=0.;
        return true;
    }
    bool Reload()
    {
        if(Grenade||Switch>0.||Reloading||Rounds==Capacity||SinceShot<.4) return false;
        Reloading=true;
        Load=0.;
        return true;
    }
    bool Ready() const {return Grenade && Switch<=0. && SinceThrow>=.94;}
    bool Draw(bool shortThrow)
    {
        if(!Ready()||Prepared) return false;
        Prepared=true;
        Short=shortThrow;
        Held=0.;
        return true;
    }
    bool Release()
    {
        if(!Prepared) return false;
        SinceThrow=0.;
        Prepared=false;
        Held=0.;
        return true;
    }
    double Kick() const
    {
        return std::exp(-SinceShot*9.65)*(1.+.22*std::sin(SinceShot*49.));
    }
    double Bolt() const
    {
        if(Reloading) return Volga::Smooth(.06,.36,Load)-Volga::Smooth(1.81,2.21,Load);
        return Volga::Smooth(.34,.51,SinceShot)-Volga::Smooth(.70,.93,SinceShot);
    }
};
}
