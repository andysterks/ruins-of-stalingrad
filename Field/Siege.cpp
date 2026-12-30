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
    int dead=0,flips=0,owner=-1,faults=0;
    const auto check=[&](bool valid,const char* label){
        if(!valid){std::cerr<<"FAIL "<<seed<<" t "<<game.state.tick*TickTime<<" "<<label<<"\n";++faults;}
    };
    for(int n=0;n<(RoundTime+120)*TickRate && game.state.phase!=Victory;++n)
    {
        film.Update(game,run,district,street,shell);
        const auto before=run.sapper;
        const int placed=before.slot<0?0:run.planting[before.slot].ticks;
        const auto order=run.orders;
        game.Advance({},&run);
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
            const int slot=run.author,team=Team(slot);
            const auto& mark=run.target;
            const auto& who=game.state.men[slot];
            const bool plantedHere=mark.source==Source::Charge;
            std::cout<<"  at "<<game.state.tick*TickTime<<" s "<<Names[slot]<<" "<<(plantedHere?"charge":team?"bomber":"Stuka")
                <<" mark ("<<mark.order.x<<","<<mark.order.y<<","<<mark.order.z<<") damage "
                <<run.failure.changed.count()<<" pits "<<run.failure.cuts.size()<<"\n";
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
            else
            {
                ++air[team];
                check(slot==team && air[team]==1,"one aircraft per team leader");
                check(OpenSky(district,who.Eye()),"caller in open");
                check(mark.Count()==(team?4:1),"air load");
            }
        }
    }
    check(game.state.phase==Victory && game.state.winner==run.house.owner && run.house.owner>=0,"complete match");
    check(flips>0 && dead>0,"real fight");
    check(!film.missed && (film.next==film.stages.size() ||
        (run.busy && run.elapsed<film.stages[film.next].tick)),"all due collision swaps completed");
    std::cout<<"siege "<<seed<<" house "<<Number(run.house.goal)<<" win "<<game.state.winner<<" flips "<<flips<<" deaths "<<dead
        <<" tries "<<attempts[0]<<" "<<attempts[1]<<" radio "<<projects[0]<<" "<<projects[1]
        <<" air "<<air[0]<<" "<<air[1]<<" holds "<<starts[0]<<" "<<starts[1]
        <<" satchels "<<planted[0]<<" "<<planted[1]<<" clear "<<survived[0]<<" "<<survived[1]
        <<" stages "<<film.applied<<" errors "<<faults<<"\n";
    return faults?1:0;
}
