#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

// These fixtures only run for the unattended offscreen recorder. They drive
// the normal match, worker queue, controls and cameras. No damage is painted
// into the map. The selected soldier must actually finish each action.
int FHouseSite::Duration() const
{
    switch(Take)
    {
    case 10:return 17;
    case 11:return 18;
    case 12:return 14;
    case 14:case 16:return 34;
    case 18:return 22;
    case 19:return 16;
    case 20:case 21:return 17;
    case 22:return 19;
    case 23:return 10;
    case 24:return 16;
    case 25:return 17;
    case 26:return 37;
    default:return 12;
    }
}

void FHouseSite::TestField(FGame& game)
{
    const bool bot=Take==22 || Take==24;
    const bool report=Take==23;
    const auto key=[&](const FKey& k,bool down){
        auto* pc=CastChecked<APlayerController>(game.Owner.GetController());
        pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,
            down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    if(Frame==-36)
    {
        Reset(game,14u,bot||report||Take==25||Take==26);
        game.Clean=false;
        auto& match=*game.Local;
        auto& lead=match.state.men[0];
        if(Take==18 || Take==26)lead.pos={6.45,-2.63,0.};
        if(Take==25 || Take==26)
        {
            match.Attendance(63);
            lead.protection=0.;
            if(Take==25)
            {
                lead.pos={-18.66,-3.32,0.};
                auto& actor=match.state.men[3];
                actor.pos={-10.24,-3.32,0.};
                actor.protection=0.;
            }
        }
        if(Take==20)lead.pos={1.44,-24.61,0.};
        if(Take==21)lead.pos={-.54,-17.92,0.};
        if(bot)
        {
            // A force already holding House 17, the other team starting
            // an approach. Only the selected bot is allowed to work.
            const int runner=Take==22?2:1;
            const int team=Team(runner);
            match.Attendance(63^(1<<runner));
            Trial.house.owner=Trial.defending=1-team;
            match.state.tick=43*TickRate;
            match.state.clock-=43.;
            Trial.since=17*TickRate;
            Trial.tryAgain=0;
            auto& actor=match.state.men[runner];
            actor.pos=team?Vec{6.28,-1.36,0.}:Vec{5.31,-8.41,0.};
            actor.yaw=-Pi*.5;
            actor.protection=0.;
            lead.pos=team?Vec{-12.44,-2.5,0.}:Vec{3.33,-4.18,0.};
            lead.protection=0.;
        }
        if(report)
        {
            // Let all six play for real before reading their scores.
            // Keep the run before the first possible heavy order.
            match.Attendance(0);
            for(int tick=0;tick<TickRate*31;++tick)match.Advance({},&Trial);
            match.Attendance(1);
            game.Picture->Intake(match.state,0);
        }
    }
    const auto test=[&](bool ok,const TCHAR* text){
        Checks+=FString(ok?TEXT("PASS "):TEXT("FAIL "))+text+TEXT("\n");
        if(!ok){++Faults;UE_LOG(LogTemp,Error,TEXT("HouseLab %d failed %s"),Take,text);}
    };
    const double t=double(Frame)/Rate;
    const auto& me=game.Local->state.men[0];
    const auto call=[&](Source type){
        Target aim;
        return Breakage::Select(*Site->Land,Trial.structures,type,me.Eye(),
            Direction(game.Aim.yaw,game.Aim.pitch),aim) && Call(game,aim);
    };
    // The crossing and roster tests use player-controller input. A render
    // frame can fall between match ticks. Only Simulate consumes key taps.
    if(Take!=18 && Take!=23 && Take!=26)game.Controls={};
    if(Take==25)game.Clean=t>=2.22 && t<14.11;
    if(Take==18)
    {
        game.Aim.yaw=Pi;
        game.Aim.pitch=-.145-.26*Smooth(9.,12.82,t)-.11*Smooth(12.82,14.1,t)
            +.54*Smooth(14.1,16.28,t)-.238*Smooth(18.8,21.8,t);
        if(Frame==Rate)key(EKeys::Five,true);
        if(Frame==Rate+2)key(EKeys::Five,false);
        if(Frame==Rate*2)test(Trial.busy && Trial.target.source==Source::Dive &&
            Trial.failure.cuts.size()==1,TEXT("Mark open pavement"));
        if(Frame==Rate*6)test(!PavingNow && Trial.craters.empty(),TEXT("Intact street during approach"));
        if(Frame==Rate*8)test(Trial.craters.size()==1 && PavingNow && Intact.IsValid() && !Pending,
            TEXT("Street and collision update together"));
        const bool forward=(t>10.3 && t<15. && me.pos.x> -4.51) || (t>17.53 && t<21.25 && me.pos.x> -11.81);
        auto* pc=CastChecked<APlayerController>(game.Owner.GetController());
        if(forward!=pc->IsInputKeyDown(EKeys::W))key(EKeys::W,forward);
        if(Frame==15*Rate || Frame==17*Rate)key(EKeys::Z,true);
        if(Frame==15*Rate+2 || Frame==17*Rate+2)key(EKeys::Z,false);
        if(Frame==16*Rate)test(me.Alive() && me.Down() && me.grounded && me.pos.z< -1.2,TEXT("Went prone below street"));
        if(Frame==18*Rate)test(me.Alive() && !me.Down() && me.grounded,TEXT("Stood up for the climb"));
        if(Frame==Rate*21)test(me.pos.x< -10.47 && me.grounded && me.pos.z>=-.06,TEXT("Walked back out of crater"));
    }
    else if(Take==19)
    {
        game.Aim={-Pi*.5,.169};
        if(Frame==-35)
        {
            // Select a repeatable four-miss example to inspect the street.
            // Dispersion is generated by the standard rules, never corrected.
            for(uint32 seed=1;seed<=256;++seed)
            {
                const auto homes=Structures(seed);
                Target candidate;
                if(!Breakage::Select(*Site->Land,homes,Source::Pass,me.Eye(),Direction(game.Aim.yaw,game.Aim.pitch),candidate))continue;
                const auto f=Resolve(homes[candidate.side],candidate);
                if(f.cuts.size()==4 && candidate.point.y> -7.9 && candidate.point.y< -5.5 &&
                    candidate.At(3).x<12. && candidate.At(3).x>1.)
                {
                    Trial.seed=seed;
                    Trial.structures=homes;
                    break;
                }
            }
        }
        if(t<1.6)
        {
            Area=true;
            Valid=Breakage::Select(*Site->Land,Trial.structures,Source::Pass,me.Eye(),Direction(game.Aim.yaw,game.Aim.pitch),Selected);
        }
        if(Frame==2*Rate)test(call(Source::Pass),TEXT("Confirm four bomb pass"));
        if(t>=2.18 && t<6.75 && me.pos.y<6.)game.Controls.forward=-1.;
        if(Frame==10*Rate)test(Trial.craters.size()==4 && PavingNow && !Pending && Trial.failure.changed.none(),
            TEXT("All four misses carved, facade intact"));
        if(Frame==15*Rate)
        {
            Reset(game,14u,false);
            test(!PavingNow && !WaterNow && !Intact && Trial.craters.empty(),TEXT("Reset replaces street and water"));
        }
    }
    else if(Take==20 || Take==21)
    {
        const bool back=Take==20;
        game.Aim.yaw=back?Pi*.5:.132;
        game.Aim.pitch=back?-.11+Smooth(6.72,10.4,t)*.258-Smooth(11.5,14.42,t)*.373:
            -1.412+1.49*Smooth(6.1,8.47,t)+.31*Smooth(10.,12.32,t);
        if(Frame==0 && !back)test(!call(Source::Dive) && !call(Source::Pass),TEXT("Radio requires open sky"));
        if(Frame==Rate)Holding=true;
        if(Frame==4*Rate)test(Trial.planting[0].ticks>0 && !Trial.busy,TEXT("Five-second hold"));
        if(Frame==7*Rate)test(Trial.busy && Trial.author==0 && Trial.chargeUsed[0] && Trial.elapsed<0,TEXT("Separate live fuse"));
        if(t>6.25 && t<9. && (back?me.pos.y>-29.25:me.pos.x> -7.24))game.Controls.forward=-1.;
        if(Frame==12*Rate && back)
        {
            Target tmp;
            test(Breakage::Select(*Site->Land,Trial.structures,Source::Dive,me.Eye(),Direction(game.Aim.yaw,.37),tmp)
                && tmp.side==West17 && RowAt(tmp.order.y)==Rear,TEXT("Radio from open rear"));
        }
        if(t>13. && back && me.pos.y< -21.14)game.Controls.forward=1.;
        if(Frame==16*Rate)
        {
            test(Trial.structures[West17].Gone(0,back?Lower:Deck,back?Rear:Hall),TEXT("Right room opened"));
            test(!Trial.structures[West17].Gone(0,Lower),TEXT("Front retained"));
            test(me.Alive() && (!back || me.pos.y> -22.93),TEXT("Observer survived and cleared breach"));

        }
    }
    else if(bot)
    {
        const auto& actor=game.Local->state.men[Take==22?2:1];
        const auto focus=Take==22?Vec{4.30,-11.78,1.28}:Vec{0.,-11.86,4.72};
        const Vec look=focus-me.Eye();
        game.Aim={look.Heading(),look.Elevation()+.218*Smooth(9.5,13.4,t)};
        if(Frame%Rate==0)UE_LOG(LogTemp,Display,TEXT("HouseLab attacker %.2f %.2f order %d progress %d"),actor.pos.x,actor.pos.y,Trial.orders,Trial.planting[Take==22?2:1].ticks);
        if(Frame==Rate*8 && Take==22)
            test(Trial.orders==1 || Trial.planting[2].ticks>0,TEXT("Rifleman starts five-second hold"));
        if(Frame==Rate*(Take==22?17:13))
        {
            test(Trial.orders==1 && Trial.author==(Take==22?2:1) && Trial.target.source==(Take==22?Source::Charge:Source::Pass),
                TEXT("Bot order reached match and presentation"));
            test(!Pending && Intact.IsValid(),TEXT("Bot collision complete"));
            if(Take==22)test(actor.Alive() && Trial.chargeUsed[2] && !Trial.chargeUsed[0],TEXT("Otto survives, own kit retained"));
        }
    }
    else if(Take==25)
    {
        // An actual missed shot alerts Lev. From this point movement,
        // reaction, stance and the decision to leave belong to the bot.
        auto& match=*game.Local;
        const auto& actor=match.state.men[3];
        const Vec street{-4.66,-3.32,0.};
        const auto aim=street-me.Eye();
        game.Aim={aim.Heading(),aim.Elevation()+Smooth(8.2,9.7,t)*(.071-aim.Elevation())-.159*Smooth(10.5,13.42,t)};
        if(Frame==Rate)test(call(Source::Dive),TEXT("Order a street strike"));
        if(Frame==9*Rate)test(Trial.craters.size()==1 && PavingNow && !Pending &&
            (Trial.target.point-street).Sq()<.1 && actor.Alive(),TEXT("Soldier at the edge of a real crater"));
        if(Frame==10*Rate)match.Attendance(63^(1<<3));
        if(t>=9.5 && t<10.24)game.Controls.held=AimIn;
        if(t>=10. && t<10.24)game.Controls.held|=HoldTrigger;
        if(Frame==10*Rate+Rate/3)test(me.ammo[0]<Weapons[0].clip && actor.suppressed>0. &&
            actor.hp==100,TEXT("Near miss, no wound"));
        if(Frame==12*Rate)
        {
            test(Trial.refuge[3].low && actor.Alive() && actor.Down() && actor.pos.z<-.35,
                TEXT("Bot went prone in street crater"));
            test(!match.field.scene.Clear(me.Eye(),actor.Eye()),TEXT("Bank between shooter and bot"));
        }
        if(Frame==16*Rate)test(actor.Alive() && !actor.Down() && !Trial.refuge[3].react &&
            actor.velocity.FlatSq()>.04,TEXT("Alive and moving again"));
    }
    else if(Take==26)
    {
        // Drive both aircraft via the player controls. Skip only the
        // uneventful wait using regular match ticks, preserving the timer.
        game.Aim={Pi,-.145};
        const auto press=[&](int second,const FKey& k){
            if(Frame==Rate*second)key(k,true);
            if(Frame==Rate*second+2)key(k,false);
        };
        press(1,EKeys::Seven);
        if(Frame==Rate*2)test(Area && Valid && Trial.AirLeft(0)==3,TEXT("Preview is free"));
        press(2,EKeys::RightMouseButton);
        if(Frame==Rate*3)test(!Area && !Trial.orders && Trial.AirReady(0),TEXT("Cancel keeps aircraft ready"));
        press(3,EKeys::Five);
        // The controller queues a press for the following frame. Measure
        // from the simulation tick that actually accepted the request.
        const auto timerMatches=[&](){
            const int age=Trial.elapsed+HouseTrial::Lead;
            return age>=TickRate && age<2*TickRate && Trial.WaitSeconds(0)==89 &&
                Trial.airWait[0]==HouseTrial::AirCooldown-age;
        };
        if(Frame==Rate*4+Rate/2)test(Trial.orders==1 && Trial.target.source==Source::Dive &&
            Trial.AirLeft(0)==2 && timerMatches(),TEXT("Stuka starts shared countdown"));
        if(Frame==Rate*14)test(!Trial.busy && !Trial.AirReady(0) && Trial.AirReady(1),
            TEXT("Only the calling squad rearming"));
        press(14,EKeys::Seven);
        if(Frame==Rate*15+Rate/2)
        {
            test(!Area && Trial.AirLeft(0)==2 && Trial.orders==1,TEXT("No bomber during Stuka cooldown"));
            for(int tick=0;tick<TickRate*77;++tick)game.Local->Advance({},&Trial);
            game.Picture->Intake(game.Local->state,0);
            test(Trial.WaitSeconds(0)==1,TEXT("Last second before rearm"));
        }
        if(Frame==Rate*17)test(Trial.AirReady(0),TEXT("Ready again after ninety seconds"));
        press(17,EKeys::Seven);
        press(18,EKeys::LeftMouseButton);
        if(Frame==Rate*19+Rate/2)test(!Area && Trial.orders==2 && Trial.target.source==Source::Pass &&
            Trial.AirLeft(0)==1 && timerMatches() && Trial.AirLeft(1)==3,
            TEXT("Four bombs cost one call and restart the timer"));
        press(20,EKeys::Escape);
        if(Frame==Rate*20+Rate/2)TestAmmo=Trial.airWait[0];
        if(Frame==Rate*21)test(Paused && TestAmmo>0 && TestAmmo==Trial.airWait[0],
            TEXT("Pausing freezes the air timer"));
        press(21,EKeys::Escape);
        if(Frame==Rate*22)test(!Paused && Trial.airWait[0]<TestAmmo,
            TEXT("Air clock resumes with the round"));
        if(Frame==Rate*33)
        {
            test(!Trial.busy && !Pending && Trial.WaitSeconds(0)>0 && me.Alive(),
                TEXT("Last call held back until the second mission clears"));
            const int remaining=Trial.airWait[0];
            if(!Trial.busy && !Pending)
                for(int tick=0;tick<remaining;++tick)game.Local->Advance({},&Trial);
            game.Picture->Intake(game.Local->state,0);
        }
        press(34,EKeys::Five);
        if(Frame==Rate*35)test(Trial.AirLeft(0)==0 && Trial.orders==3 && !Trial.AirReady(0) &&
            Trial.WaitSeconds(0)==0,TEXT("Third mission exhausts squad aircraft"));
        press(35,EKeys::Seven);
        if(Frame==Rate*36)test(!Area && Trial.orders==3 && Trial.AirLeft(1)==3,
            TEXT("No fourth mission or charge to the enemy"));
    }
    else if(report)
    {
        if(Frame==Rate)key(EKeys::Tab,true);
        if(Frame==Rate*2)test(game.Roster && !Paused,TEXT("Live K/D"));
        if(Frame==Rate*3)key(EKeys::Tab,false);
        if(Frame==Rate*4)key(EKeys::Escape,true);
        if(Frame==Rate*5)
        {
            test(Paused && !game.Roster,TEXT("Pause report"));
            key(EKeys::Escape,false);
            TestAmmo=game.Local->state.tick;
        }
        if(Frame==Rate*7)
        {
            test(game.Local->state.tick==uint32(TestAmmo),TEXT("Freeze while paused"));
            key(EKeys::Escape,true);
        }
        if(Frame==Rate*8)
        {
            test(!Paused && game.Local->state.tick>uint32(TestAmmo),TEXT("Return to fight"));
            key(EKeys::Escape,false);
            Trial.house.owner=0;
            game.Local->state.clock=.18;
        }
        if(Frame==Rate*9)test(game.Local->state.phase==Victory,TEXT("Final summary"));
    }
}

// A separate inspection angle for the clip. The walking segments use the
// actual player's eyes, including stance height and the sloped pit floor.
void FHouseSite::FieldCamera(FGame& game)
{
    const double t=double(Frame)/Rate;
    const auto view=[&](FVector eye,FVector aim,double fov)
    {
        game.Owner.Eye=(eye+Shake*.54)*100.;
        game.Owner.Look=(aim-eye).Rotation();
        game.FOV=float(fov);
    };
    if(Take==18 && t>=2.15 && t<10.36)
    {
        const auto impact=Unreal(Trial.target.point);
        const double u=Smooth(2.16,11.25,t);
        const FVector look=impact+FVector(0.,0.,6.31*(1.-Smooth(4.39,7.09,t))+.42);
        view(impact+FVector(11.52-u*5.1,-6.63+u*10.4,4.74+u*8.94),look,70.);
    }
    if(Take==19 && t>2.3)
    {
        const auto v=Smooth(2.61,14.76,t);
        view({-9.2+15.52*v,5.22+1.7*v,6.431+8.164*v},{.84,-8.5,5.4-5.13*Smooth(6.22,12.,t)},73.);
    }
    if(Take==25 && t>=2.22 && t<14.11)
    {
        const auto impact=Unreal(Trial.target.point);
        const auto& bot=game.Local->state.men[3];
        const auto soldier=Unreal(bot.pos+Up*(bot.height*.50));
        if(t<5.68)
        {
            // Look up the tram line into the dive before cutting to the street.
            const double u=Smooth(2.22,5.68,t);
            view(impact+FVector(5.2-4.*u,-2.87,2.68),
                impact+FVector(-23.,0.,35.4+5.9*u),45.-12.*u);
        }
        else if(t<9.38)
        {
            const double u=Smooth(5.68,9.38,t);
            const FVector look=impact+FVector(-1.45,0.,2.45*(1.-Smooth(5.68,7.15,t))+.30);
            view(impact+FVector(5.8-u*5.9,-6.67,6.3+u*4.),look,73.);
        }
        else
        {
            const double u=Smooth(9.38,14.11,t);
            const FVector focus=soldier+FVector(1.08*(1.-Smooth(9.8,12.1,t)),0.,0.);
            view(focus+FVector(1.61-2.8*u,-4.35,1.28+1.18*u),focus,52.);
        }
    }
    if(Take==24 && t>1.14)
        view({-15.66,4.14,6.41},{.32,-9.42,4.14},65.);
}
}
