#include "HouseStage.h"
#include <iostream>
#include <cstdlib>

using namespace Volga;
using namespace Volga::Breakage;
using namespace Volga::Play;

// A full unassisted round. Run 'trials siege 12' to replay a specific seed.
int Siege(const std::string& argument)
{
    unsigned seed=unsigned(std::atoi(argument.c_str()));
    if(!seed)seed=14;
    Works street;
    street.collapseSite=true;
    street.Build(Tenements);
    Structure shell;
    shell.Split(street);
    Arena district;
    {
        auto whole=street;
        shell.Assemble(whole,{},{});
        district.Build(whole);
    }
    Match game(district);
    HouseTrial run;
    run.Begin(game,seed,true);
    game.Attendance(0);
    HouseStage film;
    int attempts[2]{},projects[2]{},starts[2]{},planted[2]{},air[2]{},survived[2]{};
    bool spent[Players]{};
    int barrages[2]{};
    int dead=0,flips=0,owner=-1,faults=0,cover[2]{};
    uint32_t lastFlight[2]{},lastBarrage[2]{};
    const auto check=[&](bool valid,const char* label){
        if(!valid){std::cerr<<"FAIL "<<seed<<" t "<<game.state.tick*TickTime<<" "<<label<<"\n";++faults;}
    };
    for(int n=0;n<(RoundTime+120)*TickRate && game.state.phase!=Victory;++n)
    {
        film.Update(game,run,district,street,shell);
        const auto before=run.sapper;
        const int placed=before.slot<0?0:run.planting[before.slot].ticks;
        const auto order=run.orders;
        const auto beforeCover=run.refuge;
        game.Advance({},&run);
        for(int i=0;i<Players;++i)
        {
            if(!beforeCover[i].low && run.refuge[i].low)
            {
                const auto& man=game.state.men[i];
                check(man.Down() && man.pos.z<-.25,"using the crater");
                ++cover[Team(i)];
            }
        }
        if(owner!=run.house.owner){++flips;owner=run.house.owner;}
        for(auto& event:game.events)if(event.what==Kind::Knockout)++dead;
        const int active=run.sapper.slot;
        if(active>=0 && before.slot!=active)
        {
            ++attempts[Team(active)];
            if(run.sapper.radio)++projects[Team(active)];
        }
        if(active>=0 && run.planting[active].ticks==1)++starts[Team(active)];
        if(run.busy && run.elapsed==0 && run.target.source==Source::Charge && game.state.men[run.author].Alive())
            ++survived[Team(run.author)];
        if(order!=run.orders)
        {
            const auto& shot=run.StrikeAt(run.Active()-1);
            const int slot=shot.author,team=Team(slot);
            const auto& mark=shot.target;
            const auto& who=game.state.men[slot];
            const bool plantedHere=mark.source==Source::Charge;
            std::cout<<"  at "<<game.state.tick*TickTime<<" s "<<Names[slot]<<" "<<(plantedHere?"charge":mark.source==Source::Artillery?"artillery":mark.source==Source::Mortars?"mortars":mark.source==Source::Pass?"bomber":team?"dive":"Stuka")
                <<" mark ("<<mark.order.x<<","<<mark.order.y<<","<<mark.order.z<<") damage "
                <<shot.failure.changed.count()<<" pits "<<shot.failure.cuts.size()<<"\n";
            check(owner==1-team,"only attackers demolish");
            check(mark.side==run.house.goal,"active objective");
            check(who.Alive()&&!game.state.InHome(slot),"active soldier outside spawn");
            if(plantedHere)
            {
                ++planted[team];
                check(placed==Planting::Duration-1,"exact planting hold");
                check(!spent[slot],"one charge per sapper");
                spent[slot]=true;
                check((mark.point-who.Eye()).Length()<=ChargeReach,"in reach");
            }
            else if(IsBarrage(mark.source))
            {
                ++barrages[team];
                check(slot==team && barrages[team]<=3 && run.BarrageLeft(team)==3-barrages[team],"barrage budget");
                check(barrages[team]==1 || game.state.tick-lastBarrage[team]>=60*TickRate,"battery spacing");
                lastBarrage[team]=game.state.tick;
                check(run.flights[team]==air[team] && mark.Count()==(mark.source==Source::Artillery?HeavyShells:Shells),"separate barrage stock");
            }
            else
            {
                ++air[team];
                check(slot==team && air[team]<=5 && run.AirLeft(team)==5-air[team],"one call per accepted order");
                check(air[team]==1 || game.state.tick-lastFlight[team]>=60*TickRate,"air spacing");
                lastFlight[team]=game.state.tick;
                check((mark.order-before.face).FlatSq()<1.e-8 && OnBuilding(mark.side,mark.order),
                    "radio uses the captain's chosen map point");
                check(mark.Count()==(mark.source==Source::Pass?4:1),"air load");
            }
        }
    }
    check(game.state.phase==Victory && game.state.winner==run.house.owner && run.house.owner>=0,"complete match");
    check(flips>0 && dead>0,"real fight");
    check(!film.missed && (film.next==film.stages.size() ||
        (run.busy && run.time<film.stages[film.next].tick)),"all due collision swaps completed");
    std::cout<<"siege "<<seed<<" house "<<Number(run.house.goal)<<" win "<<game.state.winner<<" flips "<<flips<<" deaths "<<dead
        <<" tries "<<attempts[0]<<" "<<attempts[1]<<" radio "<<projects[0]<<" "<<projects[1]
        <<" air "<<air[0]<<" "<<air[1]<<" holds "<<starts[0]<<" "<<starts[1]
        <<" satchels "<<planted[0]<<" "<<planted[1]<<" clear "<<survived[0]<<" "<<survived[1]
        <<" barrages "<<barrages[0]<<" "<<barrages[1]<<" cover "<<cover[0]<<" "<<cover[1]<<" stages "<<film.applied<<" errors "<<faults<<"\n";
    return faults?1:0;
}
