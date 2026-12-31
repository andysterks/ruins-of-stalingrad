#include "HouseStage.h"
#include <iostream>

using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

namespace
{
int errors=0;
void Check(bool good,const char* note)
{
    if(!good){++errors;std::cerr<<"FAIL "<<note<<"\n";}
}
constexpr Vec center{-4.66,-3.32,0.};
enum class Drill { Crossing, Inside, Distant, Wounded, Grenade, Overlook, Sustained, Pursuit };
void Exercise(const Arena& road,const Crater& hole,int runner,Drill drill)
{
    Match game(road);
    HouseTrial trial;
    trial.Begin(game,14,true);
    trial.craters={hole};
    const int shooter=1-Team(runner);
    game.Attendance(63^(1<<runner));
    auto& bot=game.state.men[runner];
    auto& soldier=game.state.men[shooter];
    const bool overlook=drill==Drill::Overlook;
    const bool pursuit=drill==Drill::Pursuit;
    const bool continued=drill==Drill::Sustained;
    const bool inside=drill==Drill::Inside || overlook || continued;
    const bool hit=drill==Drill::Wounded;
    const double away=inside?0.:hole.radius+.94;
    bot.pos=center+Vec{-away,0.,0.};
    bot.pos.z=road.floor.Room(bot.pos,.66).floor;
    bot.yaw=0.;bot.protection=0.;
    soldier.pos=center+Vec{-14.,0.,0.};
    soldier.protection=0.;soldier.aim=1.;
    if(pursuit)soldier.pos=center+Vec{-hole.radius-6.42,0.,0.};
    if(overlook)soldier.pos=center+Vec{-hole.radius-.36,0.,0.};
    soldier.pos.z=road.floor.Room(soldier.pos,.66).floor;
    const auto point=hit ? bot.pos+Up*1.19 :
        drill==Drill::Distant ? bot.Eye()+Up*3.6 :
        inside ? center+Up*.81 : bot.Eye()+Up*.59;
    const auto aim=point-soldier.Eye();
    soldier.yaw=aim.Heading();
    soldier.pitch=aim.Elevation();
    int low=0,first=0;
    bool fired=false,behind=false,moved=false,escaped=false;
    int grenade=-1,retaliate=-1;
    const Vec start=bot.pos;
    for(int k=0;k<600;++k)
    {
        Orders keys{};
        keys[shooter].yaw=soldier.yaw;
        keys[shooter].pitch=soldier.pitch;
        keys[shooter].held=AimIn;
        if(!k)keys[shooter].tap=FirePress;
        if(pursuit && behind && soldier.pos.x<center.x-hole.radius+.16)
        {
            keys[shooter].held=Sprint;
            keys[shooter].forward=1.;
        }
        if(continued && (low==61 || low==121 || low==181 || low==241))
        {
            const auto follow=center-soldier.Eye();
            keys[shooter].pitch=follow.Elevation();
            keys[shooter].tap=FirePress;
        }
        if(grenade>=0 && k-grenade==42)game.state.charges[0].time=0.;
        game.Advance(keys,&trial);
        if(!k)
        {
            fired=soldier.ammo[0]==Weapons[shooter].clip-1;
            Check(hit?bot.hp<100:bot.hp==100,"shot has expected contact");
            Check(drill==Drill::Distant?bot.suppressed==0.:bot.suppressed>0.,"near-miss cue");
        }
        if(bot.Alive() && bot.Down() && bot.grounded && bot.pos.z<-.32)
        {
            if(!low)first=k;
            ++low;
            if(bot.height<=FlatHeight+.01)
                behind|=!road.scene.Clear(soldier.Eye(),bot.Eye());
            if(drill==Drill::Grenade && low==32)
            {
                grenade=k;
                game.state.charges[0]={bot.pos+Up*.27,{},2.44,shooter,true};
            }
        }
        if(pursuit && behind && trial.refuge[runner].low)
            for(const auto& e:game.events)if(e.from==runner && e.what==Kind::Fired)retaliate=k;
        if(grenade>=0 && k-grenade==40)escaped=!bot.Down() && bot.velocity.FlatSq()>.6;
        if(low && !bot.Down() && bot.pos.z>-.21 && (bot.pos-center).FlatSq()>Square(hole.radius-.14))moved=true;
    }
    std::cout<<"Shelter "<<Names[runner]<<" radius "<<hole.radius<<" drill "<<int(drill)
        <<" start z "<<start.z<<" prone at "<<first*TickTime<<" stayed "<<low*TickTime
        <<" hidden "<<behind<<" resumed "<<moved;
    if(pursuit)std::cout<<" fired back at "<<retaliate*TickTime;
    if(drill==Drill::Grenade)std::cout<<" escaped "<<escaped;
    std::cout<<"\n";
    Check(fired,"test shot fired");
    if(overlook)
    {
        Check(!behind && !low,"a shooter standing over the rim can look straight down");
        return;
    }
    if(drill==Drill::Distant){Check(!low,"unrelated gunshot does not pin the squad");return;}
    Check(first>=5 && first<(inside?40:170),"react after a delay and get below the rim");
    Check(low>=(grenade<0?60:30) && behind,"go prone and break sight");
    if(pursuit)Check(retaliate>first && behind,"after sheltering, defend against a pursuer cresting the rim");
    if(continued)Check(low>=225 && low<=251 && bot.hp==100,"near misses extend refuge but cannot pin the bot forever");
    if(drill==Drill::Grenade)Check(escaped,"stand up and run from a grenade");
    else Check(moved,"get back to the objective");
}
}
int Shelter()
{
    Works block;
    block.collapseSite=true;
    block.Build(Tenements);
    Structure shell;
    shell.Split(block);
    for(double radius:{4.64,3.11})
    {
        Crater hole{center,radius,0};
        auto road=block;
        shell.Assemble(road,{},{},Craters{hole});
        Arena district;
        district.Build(road);
        for(int runner:{2,3})
            for(auto drill:{Drill::Crossing,Drill::Inside,Drill::Distant,Drill::Wounded,Drill::Grenade,Drill::Overlook,Drill::Sustained,Drill::Pursuit})
                Exercise(district,hole,runner,drill);
    }
    std::cout<<"Cover errors "<<errors<<"\n";
    return errors?1:0;
}
