#include "HouseRoom.h"
#include "Play/HouseWire.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Breakage;

void Check(bool result,const char* invariant)
{
    if(!result)throw std::runtime_error(invariant);
}
int samples=0;
size_t largest=0;
void Snapshot(const HouseTrial& run,const Match& game)
{
    Wire::Writer bytes;
    Wire::Encode(bytes,game.state,{},game.events,&run);
    Wire::Message sample;
    Check(bytes.data.size()<=Wire::MaxFrame,"oversized round");
    Check(Wire::Decode(bytes.data,sample) && sample.house,"house snapshot rejected");
    const auto& state=sample.round;
    Check(state.tramStarts && state.carrier==-1 && state.phase==game.state.phase,"mode");
    HouseTrial copy;
    sample.house->Restore(copy,state);
    Check(copy.orders==run.orders && copy.busy==run.busy && copy.seed==run.seed,"schedule serial");
    Check(copy.house.goal==run.house.goal && copy.house.taking==run.house.taking &&
        copy.house.owner==run.house.owner && copy.house.ticks==run.house.ticks,"control");
    for(int team:{0,1})
        Check(copy.flights[team]==run.flights[team] && copy.airWait[team]==run.airWait[team] &&
            copy.barrages[team]==run.barrages[team] && copy.barrageWait[team]==run.barrageWait[team],"support stock and clocks");
    for(int i=0;i<Players;++i)
        Check(copy.chargeUsed[i]==run.chargeUsed[i] && copy.planting[i].ticks==run.planting[i].ticks,"satchel");
    for(auto side:Both)
        Check(copy.structures[side].lost==run.structures[side].lost &&
            copy.structures[side].count==run.structures[side].count &&
            copy.structures[side].seed==run.structures[side].seed,"late join building reconstruction");
    Check(copy.tram==run.tram,"late join tram panels");
    Check(copy.craters.size()==run.craters.size(),"late join craters");
    for(size_t i=0;i<run.craters.size();++i)
    {
        const auto& a=copy.craters[i];
        const auto& b=run.craters[i];
        Check((a.spot-b.spot).Sq()==0. && a.radius==b.radius && a.tick==b.tick,"exact hole");
    }
    if(run.busy)
    {
        Check(copy.elapsed==run.elapsed && copy.author==run.author && copy.target.source==run.target.source &&
            copy.target.side==run.target.side && copy.failure.end.lost==run.failure.end.lost &&
            copy.failure.last==run.failure.last && copy.failure.Timeline().size()==run.failure.Timeline().size(),"active failure");
        Check(copy.failure.carriage.before==run.failure.carriage.before &&
            copy.failure.carriage.added==run.failure.carriage.added &&
            copy.failure.carriage.tick==run.failure.carriage.tick,"tram release schedule");
        for(int i=0;i<Amount;++i)if(run.failure.changed[i])
            Check(copy.failure.detaches[i]==run.failure.detaches[i],"detachment time");
    }
    ++samples;
    largest=std::max(largest,bytes.data.size());
    bytes.data.pop_back();
    Check(!Wire::Decode(bytes.data,sample),"truncated frame accepted");
}
void Inputs()
{
    Input sample;
    sample.serial=9;sample.held=FitCharge;sample.air=AirRequest::MapPass;sample.mark={21.84,-28.42,0.};
    Wire::Writer bytes;
    Wire::Encode(bytes,sample,true);
    Input read;
    Check(bytes.data.size()==Wire::HouseInputSize && Wire::Decode(bytes.data,read,true) &&
        read.air==sample.air && read.Down(FitCharge) && (read.mark-sample.mark).Sq()<1.e-10,"house inputs");
    Check(!Wire::Decode(bytes.data,read),"mode mixing");
    bytes.data[19]=19;
    Check(!Wire::Decode(bytes.data,read,true),"invalid request type");
    bytes.data[19]=2;bytes.data[21]=90;
    Check(!Wire::Decode(bytes.data,read,true),"out of bounds target");
}
void FullStock(Field::StreetWorks& works)
{
    // Both leaders spent every call on four-bomb passes and six-round
    // mortar missions. A late join must receive even the last crater.
    Field::HouseRoom room(works);
    Match game(room.district);
    room.Begin(game,52,63);
    auto& run=room.run;
    for(int team:{0,1})
    {
        run.flights[team]=5;run.barrages[team]=3;
        run.airWait[team]=run.barrageWait[team]=0;
    }
    for(int i=0;i<4;++i)run.chargeUsed[i]=true;
    run.orders=20;
    for(int i=0;i<76;++i)
        run.craters.push_back({{double(i%19)-9.,double(i/19)-2.,0.},i<40?3.11:ShellPits[0],0});
    Snapshot(run,game);
    const auto rejected=[&](){
        Wire::Writer bytes;
        Wire::Encode(bytes,game.state,{},{},&run);
        Wire::Message frame;
        return !Wire::Decode(bytes.data,frame);
    };
    run.craters.push_back(run.craters.front());
    Check(rejected(),"reject a 77th crater");
    run.craters.pop_back();
    run.chargeUsed[0]=false;
    Check(rejected(),"order total includes satchels and both support stocks");
    ++run.barrages[1];
    Check(rejected(),"reject fourth barrage");
    --run.barrages[1];++run.flights[0];
    Check(rejected(),"reject sixth air call");
    room.Begin(game,53,63);
    Snapshot(run,game);
    run.airWait[0]=3001;
    Check(rejected(),"reject excess warmup");
    run.airWait[0]=0;run.barrageWait[1]=3001;
    Check(rejected(),"reject excess battery cooldown");
}
void StreetcarTest(Field::StreetWorks& works)
{
    Field::HouseRoom room(works);
    Match game(room.district);
    room.Begin(game,362,63);
    auto& run=room.run;
    auto& state=game.state;
    Orders cmd{};
    auto step=[&](){
        while(!room.Step(game,cmd))std::this_thread::sleep_for(std::chrono::milliseconds(1));
        Snapshot(run,game);
    };
    while(!state.Live())step();
    auto& sapper=state.men[2];
    sapper.pos=Tram::At(.33,-2.84,0.);
    sapper.grounded=true;sapper.protection=0.;
    cmd[2].held=FitCharge;cmd[2].yaw=Tram::Angle+Pi*.5;cmd[2].pitch=-.094;
    const auto panel=Tram::Bit(Tram::Part(2,Tram::Left));
    for(int t=0;t<Planting::Duration;++t)step();
    Check(run.busy && run.failure.carriage.added==panel && !run.tram,"car wall armed through player inputs");
    cmd={};
    sapper.pos=Tram::At(.33,-7.6,0.);
    const auto road=Tram::At(.33,-3.31,0.),aisle=Tram::At(.33,0.,.89),end=Tram::At(.33,3.31,0.);
    const auto trace=[&](const Arena& map){
        return map.scene.Clear(road+Up*1.41,aisle+Up*.52);
    };
    while(run.busy)
    {
        step();
        Check(trace(room.district)==(run.elapsed>=0),"panel blocks shots until the fuse expires");
    }
    Check(run.tram==panel && !trace(works.Original()),"other rooms still have an intact tram");
    Check(!room.district.scene.Clear(road+Up*1.44,end+Up*1.44),"unbroken far panel stops bullet");
    Check(room.district.floor.Path(road,aisle) && room.district.floor.Path(aisle,road),"two-way ramp");
    while(!run.AirReady(1))step();
    cmd[1].air=AirRequest::MapDive;cmd[1].mark=Tram::At(.33,-.38,0.);
    step();cmd={};
    Check(run.busy && run.failure.carriage.before==panel && run.author==1,"other leader can hit the same car");
    auto& passenger=state.men[4];
    passenger.pos=aisle;passenger.grounded=true;passenger.protection=0.;
    while(run.busy)step();
    Check(!passenger.Alive(),"direct strike reaches rider in the destroyed bay");
    Check(run.tram==run.failure.carriage.At(500) && Tram::Gone(run.tram,Tram::Part(2,Tram::Bed)),"lost central section");
    Check(room.district.scene.Clear(road+Up*1.44,end+Up*1.44),"shots through broken coach");
    Check(room.district.floor.Path(road,end),"forward crossing after tram strike");
    Check(room.district.floor.Path(end,road),"backward crossing after tram strike");
    Check(!Tram::Gone(run.tram,Tram::Nose(0)) && !Tram::Gone(run.tram,Tram::Nose(4)) &&
        !run.structures[0].lost.any() && !run.structures[1].lost.any(),"other ends and both houses spared");
    Check(room.district.walk.Route(room.district.floor,road,end).found,"bot route through the wreck");
    room.Begin(game,12,63);
    Check(!run.tram && !trace(room.district),"room reset clears wreckage");
}

void MatchTest(Field::StreetWorks& works,uint32_t seed,House expected)
{
    Field::HouseRoom room(works);
    Match game(room.district);
    room.Begin(game,seed,63);
    auto& run=room.run;
    auto& state=game.state;
    Check(run.house.goal==expected && state.phase==Muster,"opening draw");
    Orders cmd{};
    const auto step=[&](){
        while(!room.Step(game,cmd))std::this_thread::sleep_for(std::chrono::milliseconds(1));
        Snapshot(run,game);
    };
    const auto finish=[&](){
        for(int i=0;i<TickRate*19 && run.busy;++i)step();
        Check(!run.busy,"order never settled");
    };
    const auto loc=[&](Vec p){return Orient(expected,p);};
    cmd[0].air=AirRequest::MapPass;
    while(!state.Live())step();
    Check(!run.orders && run.airWait[0]==60*TickRate && run.barrageWait[1]==60*TickRate,"muster never eats warmup");
    cmd[1].air=AirRequest::MapArtillery;
    step();
    Check(!run.orders && !run.busy,"both support channels closed at the opening bell");
    cmd={};
    cmd[4].held=FitCharge;
    cmd[2].air=AirRequest::MapPass;
    cmd[0].tap=BringBarrage;
    step();
    Check(!run.orders && !run.planting[4].ticks && state.men[0].kit!=BarrageCall,"role gate");
    cmd={};
    auto& sapper=state.men[3];
    sapper.pos=loc({-.52,-17.93,0.});
    sapper.grounded=true;sapper.protection=0.;
    cmd[3].held=FitCharge;cmd[3].pitch=-1.48;
    for(int i=0;i<36;++i)step();
    Check(run.planting[3].ticks==36,"interior charge progress");
    run.TakeSeat(3);
    Check(!run.planting[3].ticks && !run.chargeUsed[3],"disconnect cancels fitting");
    for(int i=0;i<Planting::Duration-1;++i)step();
    Check(!run.busy && run.planting[3].ticks==249,"early planting");
    sapper.hp-=10;
    step();step();
    Check(!run.orders && !run.planting[3].ticks && !run.chargeUsed[3],"wound interrupted");
    cmd[3].held=0;step();
    cmd[3].held=FitCharge;
    for(int i=0;i<Planting::Duration;++i)step();
    Check(run.busy && run.author==3 && run.chargeUsed[3] && run.elapsed==-HouseTrial::Fuse,"arm exactly at 5s");
    cmd={};finish();
    Check(run.structures[expected].lost.any() && !run.structures[House(1-expected)].lost.any(),"localised satchel");
    while(run.airWait[0]>1)step();
    cmd[0].air=AirRequest::MapDive;cmd[1].air=AirRequest::MapMortars;
    step();cmd={};
    Check(!run.busy && run.orders==1 && run.AirReady(0) && run.BarrageReady(1),"early calls discarded on last warmup tick");
    auto& lead=state.men[0];
    lead.pos=loc({-8.36,-17.87,0.});lead.grounded=true;lead.protection=0.;
    cmd[0].air=AirRequest::MapDive;cmd[0].mark=-loc({0.,-13.58,0.});
    step();cmd={};
    Check(run.flights[0]==1 && run.airWait[0]==HouseTrial::SupportDelay-1 && !run.flights[1],"indoor map order");
    finish();
    Check(run.structures[House(1-expected)].lost.any(),"opposite house");
    cmd[0].air=AirRequest::MapPass;
    step();cmd={};
    Check(!run.busy && run.flights[0]==1,"cooldown bypass");
    cmd[1].air=AirRequest::MapPass;cmd[1].mark={-8.,4.,0.};
    step();cmd={};
    Check(run.target.Count()==4 && run.flights[1]==1 && run.author==1,"four bomb pass");
    finish();
    Check(!run.craters.empty(),"road holes");
    const auto hole=run.craters.front().spot;
    Check(game.field.floor.Room(hole,.22).floor<works.Original().floor.Room(hole,.22).floor-.25,"room collision isolation");
    const int remaining=run.airWait[0];
    cmd[0].air=AirRequest::MapMortars;cmd[0].mark={0.,-14.,0.};
    step();cmd={};
    Check(run.barrages[0]==1 && !run.barrages[1] && run.barrageWait[0]==60*TickRate-1 && run.flights[0]==1 && run.airWait[0]==remaining-1,
        "one mortar call during aircraft cooldown");
    Check(run.target.Count()==Shells && run.target.LastImpact()==375,"six rounds over 7.5 s");
    finish();
    cmd[0].air=AirRequest::MapMortars;step();cmd={};
    Check(!run.busy && run.orders==4,"second barrage denied during cooldown");
    cmd[0].air=AirRequest::MapArtillery;step();cmd={};
    Check(!run.busy && run.orders==4,"mortars also start the artillery timer");
    cmd[1].air=AirRequest::MapArtillery;cmd[1].mark={-4.,-3.,0.};step();cmd={};
    Check(run.busy && run.target.source==Source::Artillery && run.elapsed==1-HouseTrial::ArtilleryWarning &&
        run.target.Count()==HeavyShells && run.flights[1]==1 && run.barrages[1]==1,"other squad can fire artillery");
    finish();
    cmd[1].air=AirRequest::MapMortars;step();cmd={};
    Check(!run.busy && run.orders==5,"artillery also starts the mortar timer");
    // At the whistle it is possession, including this last tick, that matters.
    for(auto& p:state.men)p.pos=Vec{-27.,0.,0.};
    auto& man=state.men[0];man.pos=loc({-8.36,-17.87,0.});man.grounded=true;man.hp=100;
    run.house.owner=1;run.house.taking=0;run.house.ticks=Occupation::Hold-1;
    state.clock=TickTime;
    step();
    Check(state.phase==Victory && state.winner==0 && run.house.owner==0,"last tick steal");
}
}
int PrivateHouses()
{
    try
    {
        Inputs();
        auto works=std::make_unique<Volga::Field::StreetWorks>();
        FullStock(*works);
        StreetcarTest(*works);
        MatchTest(*works,14,West17);
        MatchTest(*works,8,East16);
        std::cout<<"Private Twin Houses: both goals, seats, indoor orders, craters, damage, final capture. "
            <<samples<<" single-frame restores, peak "<<largest<<" B\n";
        return 0;
    }
    catch(const std::exception& error)
    {
        std::cerr<<"FAIL private snapshot "<<samples<<": "<<error.what()<<"\n";
        return 1;
    }
}
