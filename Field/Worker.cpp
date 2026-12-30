#include "Play/Match.h"
#include "Play/Wire.h"
#include <chrono>
#include <cstdio>
#include <map>
#include <memory>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

// The gateway owns TLS, room codes, membership and its monotonic clock.
// This isolated worker alone resolves gameplay. A single copy of each
// read-only map is shared by every room that is using it.
namespace
{
using namespace Volga;
using namespace Volga::Play;
using namespace Volga::Play::Wire;
enum Command { BeginRound=1,UpdateSeats,RemoveRoom,Submit,StepRooms };
constexpr int Limit=18;
bool Send(uint32_t room,const Writer& packet)
{
    Writer head;
    head.U16(int(packet.data.size())+4);
    head.U32(room);
    if(std::fwrite(head.data.data(),1,head.data.size(),stdout)!=head.data.size())return false;
    if(std::fwrite(packet.data.data(),1,packet.data.size(),stdout)!=packet.data.size()) return false;
    return std::fflush(stdout)==0;
}
struct Session
{
    Match sim;
    Orders orders{};
    std::array<uint32_t,Players> serial{};
    std::array<uint32_t,Players> received{};
    Events events;
    Session(const Arena& map,uint32_t seed,int humans):sim(map)
    {
        sim.Begin(seed,humans);
        for(int i=0;i<Players;++i) orders[i].yaw=sim.state.men[i].yaw;
    }
    void Set(int mask)
    {
        for(int i=0;i<Players;++i)
        {
            if((mask^sim.humans)&(1<<i))
            {
                orders[i]={};
                serial[i]=0;received[i]=sim.state.tick;
                orders[i].yaw=sim.state.men[i].yaw;
                orders[i].pitch=sim.state.men[i].pitch;
            }
        }
        sim.Attendance(mask);
    }
    void Post(int i,const Input& cmd)
    {
        if(i<0 || i>=Players || !(sim.humans&(1<<i)) || !cmd.serial || cmd.serial<=serial[i])return;
        received[i]=sim.state.tick;
        serial[i]=cmd.serial;
        const uint16_t edges=orders[i].tap;
        const bool lowToss=(edges&FirePress)&&orders[i].Down(ShortLob);
        orders[i]=cmd;
        orders[i].tap|=edges;
        if(lowToss)orders[i].held|=ShortLob;
    }
    bool Pump(uint32_t id)
    {
        if(sim.state.phase==Victory)return true;
        for(int i=0;i<Players;++i) if(sim.state.tick-received[i]>14)
        {
            // A stalled connection must stop moving and firing.
            orders[i].held=orders[i].tap=0;
            orders[i].forward=orders[i].strafe=0.;
        }
        sim.Advance(orders);
        for(auto& cmd:orders)cmd.tap=0;
        events.insert(events.end(),sim.events.begin(),sim.events.end());
        if((sim.state.tick&1u) && sim.state.phase!=Victory)return true;
        Writer out;
        Encode(out,sim.state,serial,events);
        events.clear();
        return Send(id,out);
    }
};
}
int main()
{
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    std::array<Arena,DistrictCount> districts;
    for(int i=0;i<DistrictCount;++i)
    {
        Works work;
        work.Build(i);
        districts[i].Build(work);
    }
    std::map<uint32_t,std::unique_ptr<Session>> rooms;
    Writer hello;
    hello.U8(Version);hello.U8(DistrictCount);
    if(!Send(0,hello))return 1;
    uint8_t prefix[2],bytes[128];
    while(std::fread(prefix,1,2,stdin)==2)
    {
        const auto size=size_t(prefix[0])+size_t(prefix[1])*256;
        if(size<5 || size>sizeof(bytes) || std::fread(bytes,1,size,stdin)!=size)return 2;
        Reader header{{bytes,size}};
        const int op=header.U8();
        const uint32_t id=header.U32();
        if(op==StepRooms)
        {
            const int count=header.U8();
            if(!header.End()||count<1||count>4)return 3;
            for(int step=0;step<count;++step)for(auto& entry:rooms)
                if(!entry.second->Pump(entry.first))return 1;
            continue;
        }
        if(!id)continue;
        if(op==RemoveRoom){rooms.erase(id);continue;}
        if(op==BeginRound)
        {
            const int map=header.U8(),mask=header.U8();
            const uint32_t seed=header.U32();
            if(!header.End()||map>=DistrictCount||mask>=64||rooms.size()>=Limit)continue;
            rooms[id]=std::make_unique<Session>(districts[map],seed,mask);
            continue;
        }
        auto found=rooms.find(id);
        if(found==rooms.end())continue;
        if(op==UpdateSeats && size==6 && bytes[5]<64)found->second->Set(bytes[5]);
        if(op==Submit && size==6+InputSize)
        {
            Input cmd;
            if(Decode({bytes+6,InputSize},cmd))found->second->Post(bytes[5],cmd);
        }
    }
    return 0;
}
