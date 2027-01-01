#include "Desk/HouseSite.h"
#include "Desk/HouseSurface.h"
#include "Desk/StrikeChart.h"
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
    case 27:return 23;
    case 28:return 20;
    case 32:return 25;
    case 33:return 16;
    case 34:return 32;
    case 42:return 26;
#if WITH_EDITOR
    case 35:return 21;
    case 36:return 13;
    case 37:case 38:return 14;
    case 39:case 40:return 18;
    case 41:return 11;
#endif
    case 29:return 16;
    case 30:return 14;
    case 31:return 23;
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
        const bool battery=Take==28 || Take==32 || Take==33;
        const bool playing=Take==25 || Take==26 || Take==27 || Take==42 || battery;
        Reset(game,(Take==32 || Take==33)?464u:14u,bot || report || playing);
        game.Clean=false;
        auto& match=*game.Local;
        auto& lead=match.state.men[0];
        if(Take==18 || Take==26)lead.pos={6.45,-2.63,0.};
        if(playing)
        {
            match.Attendance(63);
            lead.protection=0.;
            if(battery)
            {
                lead.pos={-18.8,-3.26,0.};lead.yaw=.042;lead.pitch=.077;game.Aim={lead.yaw,lead.pitch};
                if(Take!=33)
                {
                    Trial.flights[0]=1;
                    Trial.airWait[0]=HouseTrial::SupportDelay;
                }
            }
            if(Take==42){lead.pos={-18.8,-3.26,0.};lead.yaw=-.53;lead.pitch=.154;game.Aim={lead.yaw,lead.pitch};}
            if(Take==27){lead.pos={-.44,17.91,0.};lead.yaw=0.;lead.pitch=.023;game.Aim={lead.yaw,lead.pitch};}
            if(Take==25)
            {
                lead.pos={-18.66,-3.32,0.};
                auto& actor=match.state.men[3];
                actor.pos={-10.24,-3.32,0.};
                actor.protection=0.;
            }
        }
        if(Take==29)
        {
            // Recreate a previous detonation using the normal damage rule.
            // The player then targets the surviving beam with the crosshair.
            const Vec ceiling={-.48,-14.36,3.13};
            auto& wall=Trial.structures[West17];
            wall=Resolve(wall,{Source::Charge,ceiling,-Up,ceiling,West17}).end;
            RestoreStreet(Trial.structures,Trial.structures,{},Trial.tram);
            lead.pos={-.48,Spine+.021,0.};
            match.state.men[1].pos={-1.07,Spine-.24,0.};
        }
        if(Take==34)
        {
            lead.pos=Tram::At(.33,-2.84,0.);
            lead.yaw=Pi*.5+Tram::Angle;
            lead.pitch=-.094;
            lead.protection=0.;
            game.Aim={lead.yaw,lead.pitch};
        }
        if(Take==30)
        {
            lead.pos={4.81,1.12,0.};
            match.state.men[1].pos=Orient(East16,{.4,-14.66,Height});
        }
        if(Take==31)
        {
            auto& wall=Trial.structures[West17];
            for(auto row:{Street,Rear})for(int n=-4;n<=4;++n)
            {
                if(row==Street && !n)continue;
                const Vec at{Width*n,Center(row)-Outward(row),6.62};
                const Target mark{Source::Dive,at,Up,at,West17};
                for(int j=0;j<2;++j)wall=Resolve(wall,mark).end;
            }
            RestoreStreet(Trial.structures,Trial.structures,{},Trial.tram);
            for(int i=1;i<Players;++i)Trial.Deploy(match,i);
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
            match.state.tick=90*TickRate;
            match.state.clock=RoundTime-90.;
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
    if(Take!=18 && Take!=23 && Take!=26 && Take!=27 && Take!=28 && Take!=31 && Take!=32 && Take!=42)game.Controls={};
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
            Spot=Selected.order.Flat();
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
    else if(Take==29)
    {
        game.Aim={Pi*.5,1.548-1.237*Smooth(6.13,8.47,t)};
        if(Frame==Rate)Holding=true;
        if(Frame==Rate*7)test(Trial.busy && Trial.failure.New(0,Deck,Hall),TEXT("Second charge planted on exposed joist"));
        if(t>6.18 && t<8.73 && me.pos.y>-21.71)game.Controls.forward=-1.;
        if(Frame==Rate*14)
        {
            Impact over{9.2};
            test(me.Alive() && !Site->Land->scene.Ray({-.48,Spine+.021,1.62},Up,over),
                TEXT("Operator survives. Beam and its hit surface removed"));
            test(game.Stage->Soldiers.Men[1].Broken!=0 && !game.Local->state.men[1].Alive(),
                TEXT("Point-blank satchel triggers explosive reaction"));
        }
    }
    else if(Take==30 || Take==31)
    {
        const bool east=Take==30;
        const auto point=east?Orient(East16,{.4,-14.66,0.}):Vec{0.,-13.44,0.};
        game.Aim={(point-me.pos).Heading(),.21};
        if(Frame==Rate)
        {
            Target m;
            test(Plot(*Site->Land,Trial.structures,Source::Dive,point,m) && Call(game,m),
                TEXT("Stuka placed at the marked room"));
        }
        if(Frame==12*Rate && east)
        {
            test(!game.Local->state.men[1].Alive() && game.Stage->Soldiers.Men[1].Broken!=0,
                TEXT("Exposed soldier below direct Stuka hit reacts to the blast"));
            test(game.Local->state.stats[1].deaths==1,TEXT("No second kill from falling debris"));
        }
        if(!east)
        {
            game.Clean=t>2.25 && t<14.2;
            const bool walk=(t>=12.14 && t<16.38 && me.pos.y> -12.81) ||
                (t>=18.98 && t<22.56 && me.pos.y> -20.72);
            auto* pc=CastChecked<APlayerController>(game.Owner.GetController());
            if(walk!=pc->IsInputKeyDown(EKeys::W))key(EKeys::W,walk);
            if(Frame==Rate*17 || Frame==Rate*18+Rate/2)key(EKeys::Z,true);
            if(Frame==Rate*17+2 || Frame==Rate*18+Rate/2+2)key(EKeys::Z,false);
            if(t>=12.)
                game.Aim={-Pi*.5-.39*Smooth(15.6,16.98,t)+.39*Smooth(18.56,19.8,t)-.85*Smooth(20.31,22.64,t),
                    -.075-.256*Smooth(14.,16.31,t)+.37*Smooth(16.81,17.56,t)-.328*Smooth(18.54,19.73,t)+.213*Smooth(21.38,22.56,t)};
            if(Frame==Rate*18)test(me.Alive() && me.grounded && me.Down() && me.pos.z>.33,
                TEXT("Player lies prone on the new rubble crest"));
            if(Frame==Rate*22)test(me.grounded && !me.Down() && me.pos.y< -18.7,
                TEXT("Player crosses the ruins without jumping"));
        }
        if(Frame==12*Rate && !east)
        {
            const auto& home=Trial.structures[West17];
            bool clear=true;
            for(int n=-4;n<=4;++n)for(auto row:Rows)clear&=home.Gone(n,Deck,row) && home.Gone(n,Roof,row);
            test(clear,TEXT("Final strike clears hanging floors and roof joists"));
        }
    }
    else if(Take==20 || Take==21)
    {
        const bool back=Take==20;
        game.Aim.yaw=back?Pi*.5:.132;
        game.Aim.pitch=back?-.11+Smooth(6.72,10.4,t)*.258-Smooth(11.5,14.42,t)*.373:
            -1.412+1.49*Smooth(6.1,8.47,t)+.31*Smooth(10.,12.32,t);
        if(Frame==0 && !back)
        {
            Target tmp;
            test(Breakage::Select(*Site->Land,Trial.structures,Source::Dive,me.Eye(),-Up,tmp) &&
                Breakage::Select(*Site->Land,Trial.structures,Source::Pass,me.Eye(),-Up,tmp),
                TEXT("Both aircraft available under a roof"));
        }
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
        Pointer=FStrikeChart::At(t<10.?Vec{-.62,-13.7,0.}:Vec{-5.22,-3.17,0.});
        press(1,EKeys::Seven);
        if(Frame==Rate*2)test(Area && Valid && Trial.AirLeft(0)==5,TEXT("Preview is free"));
        press(2,EKeys::RightMouseButton);
        if(Frame==Rate*3)test(!Area && !Trial.orders && Trial.AirReady(0),TEXT("Cancel keeps aircraft ready"));
        press(3,EKeys::Five);
        // The controller queues a press for the following frame. Measure
        // from the simulation tick that actually accepted the request.
        const auto timerMatches=[&](){
            const int age=Trial.elapsed+HouseTrial::Lead;
            return age>=TickRate && age<2*TickRate && Trial.WaitSeconds(0)==59 &&
                Trial.airWait[0]==HouseTrial::SupportDelay-age;
        };
        if(Frame==Rate*4+Rate/2)test(Trial.orders==1 && Trial.target.source==Source::Dive &&
            Trial.AirLeft(0)==4 && timerMatches(),TEXT("Stuka starts shared countdown"));
        if(Frame==Rate*14)test(!Trial.busy && !Trial.AirReady(0) && Trial.AirReady(1),
            TEXT("Only the calling squad rearming"));
        press(14,EKeys::Seven);
        if(Frame==Rate*15+Rate/2)
        {
            test(!Area && Trial.AirLeft(0)==4 && Trial.orders==1,TEXT("No bomber during Stuka cooldown"));
            for(int tick=0;tick<TickRate*47;++tick)game.Local->Advance({},&Trial);
            game.Picture->Intake(game.Local->state,0);
            test(Trial.WaitSeconds(0)==1,TEXT("Last second before rearm"));
        }
        if(Frame==Rate*17)test(Trial.AirReady(0),TEXT("Ready again after sixty seconds"));
        press(17,EKeys::Seven);
        press(18,EKeys::LeftMouseButton);
        if(Frame==Rate*19+Rate/2)test(!Area && Trial.orders==2 && Trial.target.source==Source::Pass &&
            Trial.AirLeft(0)==3 && timerMatches() && Trial.AirLeft(1)==5,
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
                TEXT("Third call held back until the second mission clears"));
            const int remaining=Trial.airWait[0];
            if(!Trial.busy && !Pending)
                for(int tick=0;tick<remaining;++tick)game.Local->Advance({},&Trial);
            game.Picture->Intake(game.Local->state,0);
        }
        press(34,EKeys::Five);
        if(Frame==Rate*35)test(Trial.AirLeft(0)==2 && Trial.orders==3 && !Trial.AirReady(0) &&
            Trial.WaitSeconds(0)>0 && Trial.BarrageReady(0),TEXT("Two air calls remain after the third, battery independent"));
        press(35,EKeys::Seven);
        if(Frame==Rate*36)test(!Area && Trial.orders==3 && Trial.AirLeft(1)==5,
            TEXT("No fourth mission during cooldown or charge to the enemy"));
    }
    else if(Take==34)
    {
        const auto pos=Tram::Local(me.pos);
        const auto& field=*Site->Land;
        const auto front=Tram::Bit(Tram::Part(2,Tram::Left));
        const auto s=Tram::At(.33,-2.81,1.44),inside=Tram::At(.33,0.,1.44),beyond=Tram::At(.33,2.54,1.44);
        game.Aim={Pi*.5+Tram::Angle,-.094+.28*Smooth(18.,20.,t)-.31*Smooth(25.,27.,t)};
        game.Clean=(t>7.58 && t<13.3) || (t>18.52 && t<26.34);
        if(Frame==Rate)
        {
            test(!field.scene.Clear(s,inside),TEXT("Intact tram blocks a chest-high shot"));
            Holding=true;
        }
        if(Frame==Rate*7)test(Trial.busy && !Trial.tram && Trial.failure.carriage.added==front,
            TEXT("Five seconds on the near window selects just one side"));
        if(t>6.21 && t<10.87 && pos.y>-7.41)game.Controls.forward=-1.;
        if(Frame==Rate*13)
        {
            test(Trial.tram==front && CarMask==front && me.Alive() && !Pending,TEXT("Local blast removes the near window and its bench"));
            test(field.scene.Clear(s,inside) && !field.scene.Clear(s,beyond),TEXT("Shot enters the saloon but the far side still stops it"));
        }
        if(t>13.31 && t<17.07 && pos.y<-.22)game.Controls.forward=1.;
        if(Frame==Rate*17)test(pos.y>-.61 && pos.z>.76 && me.Alive(),TEXT("Walk into saloon on the fallen panel"));
        if(t>17.12 && t<23.9 && pos.y>-7.38)game.Controls.forward=-1.;
        if(Frame==18*Rate)
        {
            Target hit;
            test(Plot(field,Trial.structures,Source::Dive,Tram::At(.33,-.38,0.),hit) && Call(game,hit),
                TEXT("Air map takes a precise mark on the roof"));
        }
        if(Frame==Rate*26)
        {
            test(me.Alive() && !Pending && CarMask==Trial.tram && Tram::Gone(CarMask,Tram::Part(2,Tram::Bed)) &&
                field.scene.Clear(s,beyond),TEXT("Stuka opens a full-height gap in the carriage"));
            test(!field.scene.Clear(Tram::At(-6.,0.,1.49),Tram::At(-4.,0.,1.49)) &&
                !field.scene.Clear(Tram::At(6.,0.,1.49),Tram::At(4.,0.,1.49)),TEXT("Both end cars remain solid cover"));
        }
        if(t>26.39 && pos.y<3.57)game.Controls.forward=1.;
        if(Frame==31*Rate)test(pos.y>3.05 && me.Alive(),TEXT("Cross both tracks on foot where the middle used to be"));
    }
    else if(Take==33)
    {
        // Audio reference for take 32. Same seed, observer, camera and
        // pavement, replacing only the first gun round with a dive bomb.
        if(Frame==FMath::RoundToInt(4.02*Rate))
        {
            Target shells,bomb;
            const auto& field=*Site->Land;
            test(Plot(field,Trial.structures,Source::Artillery,{-2.12,-7.67,0.},shells) &&
                Plot(field,Trial.structures,Source::Dive,shells.At(0),bomb) &&
                (bomb.point-shells.At(0)).Sq()<.001 && Call(game,bomb),
                TEXT("Reference bomb lands on the first shell mark"));
        }
        if(Frame==Rate*13)test(Trial.craters.size()==1 && Trial.structures[West17].lost.none(),
            TEXT("Single isolated bomb at street level"));
        game.Clean=t>=8.31;
    }
    else if(Take==28 || Take==32)
    {
        const bool heavy=Take==32;
        const auto type=heavy?Source::Artillery:Source::Mortars;
        const auto press=[&](double sec,const FKey& k){
            const int f=FMath::RoundToInt(sec*Rate);
            if(Frame==f)key(k,true);
            if(Frame==f+2)key(k,false);
        };
        const auto stamp=[&](double sec){return Frame==FMath::RoundToInt(sec*Rate);};
        if(Frame==0)TestAmmo=me.ammo[Primary];
        const auto mark=heavy?Vec{-2.12,-7.67,0.}:Vec{.12,-3.,0.};
        Pointer=FStrikeChart::At(Vec{-9.,-13.,0.}+(mark-Vec{-9.,-13.,0.})*Smooth(1.3,3.15,t));
        press(.36,EKeys::M);
        if(stamp(.66))test(Area && !Trial.AirReady(0),TEXT("Chart opens while planes rearm"));
        if(t>=.62 && t<=1.12)Pointer={FStrikeChart::Left+72.,FStrikeChart::Top+(heavy?3.:2.)*FStrikeChart::Step+26.};
        press(.84,EKeys::LeftMouseButton);
        if(stamp(1.18))test(Area && MapAircraft==type && !Trial.orders,TEXT("Barrage selector"));
        press(1.28,EKeys::Escape);
        press(1.59,heavy?EKeys::Nine:EKeys::Eight);
        if(stamp(3.35))test(Area && Valid && MapAircraft==type && Trial.BarrageReady(0),
            TEXT("Barrage shortcut opens the matching chart"));
        press(4.02,EKeys::LeftMouseButton);
        if(stamp(4.53))
        {
            test(!Area && !game.Owner.bMenu && Trial.busy && Trial.orders==1 && Trial.target.source==type &&
                (Trial.target.order-mark).FlatSq()<1.e-9 && me.ammo[Primary]==TestAmmo && !Trial.BarrageReady(0) &&
                Trial.BarrageReady(1) && Trial.AirLeft(0)==4 && Trial.WaitSeconds(0)<60 && Trial.BarrageLeft(0)==2 && Trial.BarrageSeconds(0)==60,TEXT("One call, no air or weapon use"));
            bool bounded=Trial.target.Count()==(heavy?HeavyShells:Shells);
            for(int i=0;i<Trial.target.Count();++i)
                bounded&=(Trial.target.At(i)-mark).FlatSq()<=Square(ScatterRadius(type));
            test(bounded,TEXT("Shells land inside the requested circle"));
        }
        game.Clean=heavy?(t>=8.31 && t<22.):(t>=7.16 && t<17.46);
        if(heavy)
        {
            if(stamp(9.69))test(Trial.elapsed<0 && Trial.craters.empty(),TEXT("Warning before gun impacts"));
            if(stamp(16.21))test(Trial.busy && Trial.target.Count()==8 && Trial.target.Gap()==TickRate &&
                Trial.elapsed>=6*TickRate && Trial.elapsed<Trial.target.LastImpact(),TEXT("Seven heavy impacts with one left"));
            if(stamp(17.3))test(Trial.elapsed>=Trial.target.LastImpact() && Trial.craters.size()==4,
                TEXT("Eighth artillery shell lands at seven seconds"));
            if(stamp(22.22))test(!Trial.busy && !Pending && Trial.craters.size()==4 &&
                Trial.structures[West17].Gone(1,Roof) && Trial.structures[East16].lost.none(),
                TEXT("Four artillery craters and four actual roof contacts"));
            if(stamp(22.23))test(CheckStreetSurface(*this),TEXT("Artillery rendering and collision agree at tile edges"));
            press(22.43,EKeys::Eight);
            if(stamp(22.84))test(!Area && Trial.orders==1 && Trial.BarrageLeft(0)==2 && Trial.BarrageSeconds(0)>0,TEXT("Mortars share the artillery cooldown"));
            press(23.04,EKeys::M);
            if(stamp(24.1))test(Area && !Trial.BarrageReady(0),TEXT("Guns rearming on map"));
            return;
        }
        if(stamp(15.32))test(Trial.busy && Trial.elapsed<Trial.target.LastImpact(),TEXT("No early end to barrage"));
        if(stamp(17.95))test(!Trial.busy && !Pending && Trial.structures[West17].lost.none() &&
            Trial.structures[East16].lost.none(),TEXT("Barrage settled, intact structures protected"));
        press(18.2,EKeys::Eight);
        if(stamp(18.71))test(!Area && Trial.orders==1 && Trial.BarrageLeft(0)==2 && Trial.BarrageSeconds(0)>0,TEXT("Second request blocked"));
        press(18.98,EKeys::M);
        if(stamp(19.4))test(Area && !Trial.BarrageReady(0),TEXT("Rearming barrage on squad map"));
    }
    else if(Take==27)
    {
        // Only the missing hardware pointer is supplied offscreen. The
        // controller handles real presses, mouse capture, cancel and fire.
        const auto press=[&](double sec,const FKey& k){
            const auto f=FMath::RoundToInt(sec*Rate);
            if(Frame==f)key(k,true);
            if(Frame==f+2)key(k,false);
        };
        const auto stamp=[&](double sec){return Frame==FMath::RoundToInt(sec*Rate);};
        const Vec mark{5.14,-14.35,0.};
        if(Frame==0)
        {
            TestAmmo=me.ammo[Primary];
            bool alignment=true;
            for(auto size:{FIntPoint(960,540),FIntPoint(1024,768),FIntPoint(1440,900),
                FIntPoint(1920,1080),FIntPoint(3440,1440),FIntPoint(3840,2160)})
            {
                const float scale=ScreenScale(size.X,size.Y);
                for(double x:{-31.82,-5.14,0.,5.7,31.84})for(double y:{-42.85,-21.62,-14.35,0.,13.35,21.62,42.85})
                {
                    const Vec wanted{x,y,0.};
                    const auto drawn=FStrikeChart::At(wanted)*scale;
                    const auto mouse=FStrikeChart::Cursor(size.X,size.Y,
                        FMath::RoundToFloat(size.X*.5+drawn.X),FMath::RoundToFloat(size.Y*.5+drawn.Y));
                    Vec click;
                    alignment&=FStrikeChart::Read(mouse,click) && (click-wanted).FlatSq()<Square(.11);
                }
            }
            test(alignment,TEXT("Cursor aligns to within a pixel across six aspect and size combinations"));
            test(Site->Land->floor.Room(me.Eye(),0.,.08).ceiling<17. &&
                !Site->Land->scene.Clear(me.Eye(),mark+Up*4.5),TEXT("Sheltered in the other house with no view of the target"));
        }
        Pointer=FStrikeChart::At({-4.,2.,0.});
        if(t>=1.48 && t<2.4)Pointer={720.,310.};
        // Aim at the centre of the visible second row, even when adding
        // support options changes the button spacing.
        if(t>=2.4 && t<3.1)Pointer={FStrikeChart::Left+.5*FStrikeChart::Width,
            FStrikeChart::Top+FStrikeChart::Step+.5*FStrikeChart::Height};
        if(t>=3.1)Pointer=FStrikeChart::At(Vec{-.51,1.25,0.}+(mark-Vec{-.51,1.25,0.})*Smooth(3.25,4.74,t));
        press(1.,EKeys::Seven);
        if(stamp(1.4))test(Area && Valid && game.Owner.bMenu && MapAircraft==Source::Pass &&
            Trial.AirLeft(0)==5,TEXT("7 opens a free bombing map in cover"));
        press(2.,EKeys::LeftMouseButton);
        if(stamp(2.25))test(Area && !Valid && !Trial.orders,TEXT("Off chart click ignored"));
        press(2.65,EKeys::LeftMouseButton);
        if(stamp(3.))test(Area && MapAircraft==Source::Dive && !Trial.orders,TEXT("Clickable precision selector"));
        press(3.18,EKeys::Seven);
        press(3.73,EKeys::Tab);
        press(4.18,EKeys::MouseScrollDown);
        if(stamp(5.))
            test(Area && Valid && (Spot-mark).Sq()<1.e-9 && MapAircraft==Source::Pass && !game.Roster
                && me.kit==Primary && game.Local->state.clock<416.,TEXT("Exact far room, live time, no stray controls"));
        if(stamp(5.5))key(EKeys::LeftMouseButton,true);
        if(stamp(6.44))
        {
            test(!Area && !game.Owner.bMenu && Trial.busy && Trial.orders==1 && Trial.target.source==Source::Pass &&
                Trial.target.side==West17 && (Trial.target.order-mark).FlatSq()<1.e-9 && Trial.WaitSeconds(0)==60,
                TEXT("Send four bombs across the street from indoors"));
            test(me.ammo[Primary]==TestAmmo && Trial.AirLeft(0)==4,TEXT("Held confirm never fires gun or sends again"));
            key(EKeys::LeftMouseButton,false);
        }
        if(stamp(7.))test(!ReleaseMouse && !game.Controls.Down(HoldTrigger),TEXT("Mouse captured again after release"));
        press(7.14,EKeys::M);
        press(7.32,EKeys::LeftMouseButton);
        if(stamp(7.5))test(Area && Trial.orders==1 && Trial.AirLeft(0)==4 && me.ammo[Primary]==TestAmmo,
            TEXT("Reopen in flight and inspect the live order without spending a second call"));
        press(7.58,EKeys::M);
        if(stamp(7.7))game.Clean=true;
        press(16.26,EKeys::M);
        press(16.62,EKeys::LeftMouseButton);
        if(stamp(16.84))test(Area && !Trial.busy && !Trial.AirReady(0) && Trial.orders==1,
            TEXT("Planning during cooldown is read only with hidden HUD"));
        press(17.,EKeys::M);
        if(stamp(17.5))
        {
            test(!Trial.busy && !Pending && Trial.structures[West17].count==1 &&
                Trial.structures[East16].count==0 && me.Alive(),TEXT("Confirmed flight resolved over marked house"));
            Reset(game,14u,true);
            game.Local->Attendance(63);
        }
        press(18.,EKeys::M);
        press(18.45,EKeys::Escape);
        if(stamp(18.75))test(!Area && !Paused && !game.Owner.bMenu && !Trial.orders,
            TEXT("Escape cancels without pausing"));
        press(19.,EKeys::Seven);
        press(19.32,EKeys::Seven);
        if(stamp(19.58))test(!Area && !Trial.orders && Trial.AirReady(0),TEXT("7 toggles off for free"));
        press(19.82,EKeys::M);
        press(20.12,EKeys::Five);
        if(stamp(20.42))test(game.Local->state.InHome(0) && Area && MapAircraft==Source::Dive &&
            Trial.AirLeft(0)==5,TEXT("M then 5 selects map dive from spawn"));
        if(t>=20.42)Pointer=FStrikeChart::At({-7.96,21.75,0.});
        press(20.72,EKeys::LeftMouseButton);
        if(stamp(21.))
        {
            test(!Area && Trial.orders==1 && Trial.target.source==Source::Dive && Trial.target.side==East16 &&
                RowAt(Orient(East16,Trial.target.order).y)==Rear,TEXT("Map precision strike at east rear from spawn"));
            Reset(game,14u,true);
            game.Local->Attendance(63);
        }
        press(21.32,EKeys::M);
        if(stamp(21.66))
        {
            test(Area && game.Owner.bMenu && Trial.AirReady(0) && Trial.BarrageReady(0),TEXT("Map and both radios ready after reset"));
            auto& player=game.Local->state.men[0];
            player.hp=0;player.knocked=5.;
        }
        if(stamp(22.))test(!Area && !game.Owner.bMenu && !Trial.orders,TEXT("Death closes the chart without charging"));
    }
    else if(Take==42)
    {
        // Keep the officer on the actual map and mouse input path. The
        // second leader calls while we aim and again before the first hit.
        const auto at=[&](double sec){return Frame==FMath::RoundToInt(sec*Rate);};
        const auto press=[&](double sec,const FKey& k){
            if(at(sec))key(k,true);
            if(Frame==FMath::RoundToInt(sec*Rate)+2)key(k,false);
        };
        const auto enemy=[&](Source kind,Vec where){
            Target hit;
            const bool ok=Plot(*Site->Land,Trial.structures,kind,where,hit) && Trial.Arm(hit,1);
            if(ok)Present(game);
            return ok;
        };
        Pointer=FStrikeChart::At(t<6.?Vec{5.14,-14.35,0.}:Vec{8.,4.5,0.});
        if(at(.3))test(Trial.AirReady(0) && Trial.BarrageReady(0) && Trial.AirReady(1) &&
            Trial.BarrageReady(1) && game.Local->state.clock>417.,TEXT("Opening seconds, both squads ready"));
        press(.6,EKeys::Seven);
        if(at(1.25))test(Area && enemy(Source::Pass,{-6.,-14.,0.}) && Area && Trial.AirReady(0),
            TEXT("Enemy bombers leave our map open and ready"));
        press(2.,EKeys::LeftMouseButton);
        if(at(2.4))test(!Area && Trial.Active()==2 && Trial.flights[0]==1 && Trial.flights[1]==1 &&
            Trial.BarrageReady(0) && Trial.BarrageReady(1) && ExtraViews.Num()>0,
            TEXT("Two bombing runs in flight, distinct visuals, guns ready"));
        if(at(4.2))test(enemy(Source::Artillery,{-.75,-2.,0.}) && Trial.Active()==3,TEXT("Incoming artillery over both approaches"));
        press(7.69,EKeys::Eight);
        if(at(8.2))test(Area && Valid && Trial.structures[West17].lost.any() && Trial.BarrageReady(0),
            TEXT("Mortar map open while the facade is falling"));
        press(8.6,EKeys::LeftMouseButton);
        if(at(9.))test(!Area && Trial.Active()==4 && Trial.orders==4 && Trial.WaitSeconds(0)<Trial.BarrageSeconds(0) &&
            Trial.BarrageLeft(0)==2 && Trial.AirLeft(0)==4,TEXT("Mortars accepted during debris, separate clocks"));
        press(9.5,EKeys::Nine);
        if(at(10.))test(!Area && Trial.orders==4,TEXT("Artillery respects the mortar timer"));
        if(at(25.))
        {
            test(!Pending && !Trial.busy && Trial.orders==4 && me.Alive(),TEXT("All four orders finish on the same street"));
            test(Trial.structures[West17].count+Trial.structures[East16].count==4 &&
                Piles[West17] && Trial.structures[West17].lost.any(),TEXT("House damage and rubble survive later shells"));
            test(PavingNow && Trial.craters.size()>1,TEXT("Later craters persist alongside rubble"));
            test(CheckStreetSurface(*this),TEXT("Overlapping strikes left every crater and wall in sync"));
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
    if(Take==34)
    {
        if(t>7.58 && t<13.3)
        {
            const double u=Smooth(7.58,13.3,t);
            view(Unreal(Tram::At(-6.32+3.49*u,-8.24,3.47-1.49*u)),Unreal(Tram::At(-.56,-.28,1.8)),64.);
        }
        if(t>18.52 && t<26.34)
        {
            const double u=Smooth(18.52,26.34,t);
            view(Unreal(Tram::At(8.37-5.94*u,-10.44,4.71+4.82*u)),
                Unreal(Tram::At(0.,0.,2.74-1.88*Smooth(23.8,26.34,t))),62.);
        }
    }
    if(Take==29 && t>8.93)
        view({-.08,-19.77,1.61},{-.52,-16.6,2.13+1.68*Smooth(11.31,14.,t)},81.);
    if(Take==30 && t>1.4)
        view({4.13-3.28*Smooth(2.,13.,t),3.86,7.-3.11*Smooth(6.9,12.,t)},{-.41,14.03,5.52-3.9*Smooth(7.,12.,t)},63.);
    if(Take==31 && t>=0. && t<14.2)
        view({-7.+14.*Smooth(0.,14.,t),-4.23,2.72+5.61*Smooth(7.,14.,t)},{0.,-17.,3.35-2.56*Smooth(7.,13.,t)},96.);
    if((Take==32 || Take==33) && t>=8.31 && t<22.)
    {
        const double u=Smooth(8.31,20.,t),v=Smooth(17.75,22.,t);
        view({-14.76+10.33*u,10.86-2.37*u-3.92*v,13.34+2.77*u-6.41*v},
            {-.7-2.03*u,-6.68+.96*u+2.7*v,1.7-.95*u-.64*v},71.);
    }
    if(Take==28 && t>=7.16 && t<17.46)
    {
        const double u=Smooth(7.16,17.46,t);
        view({-15.84+5.2*u,9.72-2.66*u,12.72+3.14*u},{-.31,-3.54,1.45},75.);
    }
    if(Take==27 && t>=7.7 && t<17.5)
    {
        const double u=Smooth(7.7,17.5,t);
        view({-11.4+14.3*u,6.46-3.*u,12.78-9.*u},{3.31,-13.6,8.36-4.83*u},69.);
    }
    if(Take==24 && t>1.14)
        view({-15.66,4.14,6.41},{.32,-9.42,4.14},65.);
}
}
