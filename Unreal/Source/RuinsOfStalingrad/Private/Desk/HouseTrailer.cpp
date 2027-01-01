#include "Desk/HouseSite.h"

#if WITH_EDITOR
#include "Desk/DispatchGame.h"
#include "Desk/StrikeChart.h"
#include "Misc/CommandLine.h"

// Offscreen takes for the Twin Houses trailer. Cameras and starting lineups
// belong here. Movement, ballistics, destruction, rubble and audio stay in
// the game. No cinematic switches are present in the packaged client.
namespace Dispatch
{
using namespace Volga;
using namespace Volga::Breakage;
using namespace Volga::Play;
namespace
{
constexpr Vec DiveMark{8.49,-13.21,0.},PassMark{-4.6,-8.9,0.},GunMark{-12.,-26.9,0.};

void Ruin(Houses& homes)
{
    auto& house=homes[West17];
    // Set the scene like a client receiving the final street. Resolve every
    // hit against the damage left by the last one. Leave a few outer piers.
    for(auto row:{Street,Rear})
        for(int n:{-3,3,-1,1,0})
        {
            const Vec spot{Width*n,Center(row)-Outward(row),6.62};
            house=Resolve(house,{Source::Dive,spot,Up,spot,West17}).end;
        }
    for(int n:{-3,-1,1,3})
    {
        const Vec wall{Width*n+.55,Spine+.05,1.25};
        house=Resolve(house,{Source::Charge,wall,North,wall,West17}).end;
    }
}
Vec Ridge(const Arena& field)
{
    Vec best{0.,-14.,0.};
    double quality=-1.e8;
    for(int x=-11;x<=11;++x)for(int y=0;y<=26;++y)
    {
        Vec p{x*.33,-12.6-y*.31,2.};
        if(!field.floor.CanStand(p,FullHeight,2.51) || !Inside(West17,p) || p.z>=Height-.38)continue;
        const double score=p.z-.14*std::abs(p.x)-.10*std::abs(p.y+15.5);
        if(score>quality){quality=score;best=p;}
    }
    return best;
}
}
void FHouseSite::TrailerSetup(FGame& game)
{
    const double t=double(Frame)/Rate;
    if(Frame==-36)
    {
        // Match the seed of the double satchel breach in take 16.
        const bool sequence=Take!=35 && Take!=39;
        uint32 seed=sequence?19u:14u;
        FParse::Value(FCommandLine::Get(),TEXT("StreetSeed="),seed);
        Reset(game,seed,Take==35 || Take==36 || Take==40);
        auto& match=*game.Local;
        auto& p=match.state.men[0];
        if(sequence)
        {
            // Start each angle where the last one left off. Resolve the two
            // satchel contacts and plot subsequent marks against the surviving
            // roof. Rebuild the same cover, holes and traces as a late join.
            const auto apply=[&](const Target& hit)
            {
                auto& state=Trial.structures[hit.side];
                const auto broken=Resolve(state,hit);
                state=broken.end;
                Trial.craters.insert(Trial.craters.end(),broken.cuts.begin(),broken.cuts.end());
                RestoreStreet(Trial.structures,Trial.structures,Trial.craters,Trial.tram);
            };
            for(double x:{5.49,1.42})
            {
                Target charge;
                if(Select(*Site->Land,Trial.structures,Source::Charge,{x,-10.57,1.62},Direction(-Pi*.5,-.072),charge))apply(charge);
                else ++Faults;
            }
            const auto strike=[&](Source type,Vec spot)
            {
                Target hit;
                if(Plot(*Site->Land,Trial.structures,type,spot,hit))apply(hit);
                else ++Faults;
            };
            if(Take==38 || Take==40 || Take==36)strike(Source::Dive,DiveMark);
            if(Take==40 || Take==36)strike(Source::Pass,PassMark);
            if(Take==36)strike(Source::Artillery,GunMark);
            UE_LOG(LogTemp,Display,TEXT("Street: starting after %d strikes with %d sections down"),
                int(Trial.structures[West17].count),int(Trial.structures[West17].lost.count()));
        }
        if(Take==35)match.Attendance(0);
        else if(Take==36)
        {
            match.Attendance(63);
            Ruin(Trial.structures);
            RestoreStreet(Trial.structures,Trial.structures,Trial.craters,Trial.tram);
            Trial.house.goal=West17;
            // Allow the pre-roll, 13-second take and mixer flush to finish
            // before the match pauses to show the final standings.
            match.state.clock=19.;
            p.pos=Ridge(*Site->Land);p.yaw=1.43;p.pitch=-.04;
            p.protection=0.;
            game.Aim={p.yaw,p.pitch};
            UE_LOG(LogTemp,Display,TEXT("Street: defender %.2f %.2f %.2f, %d sections down"),
                p.pos.x,p.pos.y,p.pos.z,int(Trial.structures[West17].lost.count()));
        }
        else
        {
            if(Take==40)
            {
                match.Attendance(63);
                Trial.house.goal=West17;
                Trial.house.owner=1;
                match.state.clock=91.;
                Trial.flights[0]=2;
                Trial.barrages[0]=1;
                Trial.airWait[0]=47*TickRate;
                Trial.barrageWait[0]=0;
            }
            // Keep the observer and reserves out of the impact zone.
            for(int i=0;i<Players;++i)
            {
                auto& man=match.state.men[i];
                man.pos=Volga::Block(Tenements,true).Home(Team(i))+East*((Class(i)-1)*1.37);
                man.yaw=(Vec{0.,-14.,0.}-man.pos).Heading();
                man.pitch=.02;
            }
            if(Take==41)
            {
                p.pos={4.25,-.33,0.};p.yaw=-1.89;p.pitch=.185;
                game.Aim={p.yaw,p.pitch};
            }
        }
        game.Picture->Intake(match.state,0);
    }
    auto& me=game.Local->state.men[0];
    game.Controls={};
    External=true;
    game.Clean=true;
    if(Take==35)
    {
        // Follow the leader's actual AI inputs and let the player camera
        // take over as the two squads meet. No extra aim or hit logic.
        External=t<3.4;
        game.Clean=External;
        game.Aim={me.yaw,me.pitch};
        if(Frame%Rate==0)
            UE_LOG(LogTemp,Display,TEXT("Street: live %d [%.2f %.2f %.2f], hp %d, magazine %d"),
                Frame/Rate,me.pos.x,me.pos.y,me.pos.z,me.hp,me.ammo[Primary]);
        return;
    }
    if(Take==36)
    {
        game.Aim={1.45-.22*Smooth(1.,4.5,t)+.54*Smooth(5.,9.5,t),-.05+.072*Smooth(.75,4.3,t)};
        if(t<1.15)game.Controls.held=HoldDuck;
        if(t>2.2 && t<4.1)game.Controls.held|=AimIn;
        if(Frame==11*Rate)
        {
            const bool captured=Trial.house.owner==0 && Trial.house.bodies[0]==1 && Trial.house.bodies[1]==0;
            if(!captured || !me.Alive() || !me.grounded || me.pos.z<.2)
            {
                ++Faults;
                UE_LOG(LogTemp,Error,TEXT("HouseLab defender did not hold the rubble"));
            }
        }
        return;
    }
    if(Take==41)game.Aim={-1.83+.32*Smooth(7.,10.7,t),.19-.082*Smooth(7.,10.7,t)};
    if(Take==40 && Frame>=0 && t<2.5)
    {
        game.Clean=false;
        MapAircraft=Source::Artillery;
        Area=true;
        const Vec from{.4,-6.7,0.};
        Pointer=FStrikeChart::At(from+(GunMark-from)*Smooth(.18,1.81,t));
        Valid=FStrikeChart::Read(Pointer,Spot);
        return;
    }
    if(Frame!=(Take==40?5*Rate/2:Rate))return;
    if(Take==40)
    {
        if(!Valid || (Spot-GunMark).FlatSq()>.0001)++Faults;
        CloseChart(game);
    }
    const Source kind=(Take==37 || Take==41)?Source::Dive:Take==38?Source::Pass:Take==39?Source::Mortars:Source::Artillery;
    const Vec mark=(Take==37 || Take==41)?DiveMark:Take==38?PassMark:
        Take==39?Vec{1.31,-6.62,0.}:Spot;
    Target target;
    if(!Plot(*Site->Land,Trial.structures,kind,mark,target) || !Call(game,target))
    {
        ++Faults;
        UE_LOG(LogTemp,Error,TEXT("HouseLab camera rehearsal did not launch"));
        return;
    }
    for(int i=0;i<target.Count();++i)
    {
        const auto at=target.At(i);
        UE_LOG(LogTemp,Display,TEXT("Street: impact %d at %.2f %.2f %.2f"),i,at.x,at.y,at.z);
    }
}

void FHouseSite::TrailerCamera(FGame& game)
{
    const double t=double(FMath::Max(Frame,0))/Rate;
    const auto view=[&](FVector eye,FVector aim,double fov,double roll=0.)
    {
        Viewer=eye;
        game.Owner.Eye=(eye+Shake*.53)*100.;
        game.Owner.Look=(aim-eye).Rotation();
        game.Owner.Look.Roll=roll;
        game.FOV=float(fov);
    };
    if((Take==35 && t<.34) || (Take==36 && t>=12.6))
    {
        // Both ends of the site's before/after comparison use this camera.
        view({-3.4,9.15,9.9},{0.,-15.8,4.55},88.);
        return;
    }
    if(Take==35 && External)
        view({-7.33+2.08*t,5.67-.58*t,9.62-.81*t},
            {1.12+.23*t,-13.2,5.03-.47*t},73.-1.5*t);
    if(Take==36)
    {
        const auto hero=Unreal(game.Local->state.men[0].pos);
        const double retreat=Smooth(2.,12.8,t),rise=Smooth(4.,12.4,t);
        const double a=-1.22+.57*Smooth(0.,6.5,t)+.51*retreat;
        const double radius=2.29+.135*t+13.*retreat;
        view(hero+FVector(std::sin(a)*radius,std::cos(a)*radius,1.35+.09*t+8.7*rise),
            hero+FVector(0.,0.,1.12+.23*Smooth(.84,1.53,t)-1.55*rise),45.+29.*retreat);
    }
    if(Take==37 || Take==38)
    {
        const bool dive=Take==37;
        if(t<5.52)
        {
            const double u=Smooth(1.2,5.53,t);
            const auto fly=Heading.Vector();
            auto side=FVector::CrossProduct(FVector::UpVector,fly).GetSafeNormal();
            view(Craft+side*(dive?18.:22.)+fly*(11.5-11.*u)+FVector(0.,0.,dive?-7.2+7.*u:-12.+3.9*u),
                Craft+fly*.22-FVector::UpVector*(.7*u),dive?57.:55.,-6.+9.*u);
        }
        else
        {
            const double u=Smooth(5.35,13.78,t);
            if(dive)view({.46+6.8*u,1.48-2.9*u,2.06+1.31*u},
                {7.7,-12.7,5.37-2.51*u},69.);
            else view({7.94-13.28*u,-1.3+4.03*u,13.32-8.3*u},
                {-6.11,-13.66,6.97-4.11*u},78.);
        }
    }
    if(Take==41)
    {
        const auto u=Smooth(5.4,9.82,t);
        view({3.06+.23*u,1.37+.2*u,1.04-.04*u},{6.08,-12.47,3.35-.42*u},69.);
    }
    if(Take==39)
        view({-14.37+.67*t,1.93-.19*t,1.04+.09*t},{1.91,-5.67,1.55},71.);
    if(Take==40)
    {
        const double u=Smooth(5.21,15.9,t);
        view({-16.88+14.94*u,-.18-6.43*u,10.74-8.45*u},
            {-5.3,-12.96,3.65-1.73*u},75.);
    }
}
}
#endif
