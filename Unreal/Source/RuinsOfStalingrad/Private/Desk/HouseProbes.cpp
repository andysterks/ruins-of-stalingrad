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
        Reset(game,14u,bot||report);
        game.Clean=false;
        auto& match=*game.Local;
        auto& lead=match.state.men[0];
        if(Take==18)lead.pos={6.45,-2.63,0.};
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
    if(Take!=18 && Take!=23)game.Controls={};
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
    if(Take==24 && t>1.14)
        view({-15.66,4.14,6.41},{.32,-9.42,4.14},65.);
}
}
