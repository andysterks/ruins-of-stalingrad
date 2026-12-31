#include "Play/HouseWire.h"
#include <bit>

namespace Volga::Play::Wire
{
using namespace Volga::Breakage;
namespace
{
constexpr int MaxOrders=2*(HouseTrial::AirLimit+HouseTrial::BarrageLimit)+4;
constexpr int MaxHoles=2*(HouseTrial::AirLimit*Drops+HouseTrial::BarrageLimit*std::max(Shells,HeavyShells));
static_assert(MaxOrders<=255 && MaxHoles<=255 && HouseTrial::SupportDelay<=65535);
void Bits(Writer& out,const Mask& bits)
{
    for(int j=0;j<Amount;j+=8)
    {
        unsigned octet=0;
        for(int k=0;k<8 && k+j<Amount;++k)if(bits[k+j])octet|=1u<<k;
        out.U8(int(octet));
    }
}
Mask Bits(Reader& in)
{
    Mask result;
    for(int j=0;j<Amount;j+=8)
    {
        const int octet=in.U8();
        for(int k=0;k<8;++k)if(octet&(1<<k))
        {
            if(j+k>=Amount)in.ok=false;
            else result.set(j+k);
        }
    }
    return result;
}
// The terrain is meshed from the actual crater centres. Preserve their
// exact doubles to keep a rim on the same side of a triangle on both ends.
void Horizontal(Writer& out,Vec p)
{
    for(double v:{p.x,p.y})
    {
        const auto bits=std::bit_cast<uint64_t>(v);
        out.U32(uint32_t(bits));out.U32(uint32_t(bits>>32));
    }
}
Vec Horizontal(Reader& in)
{
    const auto scalar=[&](){
        const uint64_t lo=in.U32();
        const auto v=std::bit_cast<double>(lo|(uint64_t(in.U32())<<32));
        if(!(v>=-128. && v<=128.))in.ok=false;
        return v;
    };
    return {scalar(),scalar(),0.};
}
void Hole(Writer& out,const Crater& c)
{
    Horizontal(out,c.spot);
    // Each barrage has three crater profiles and a fixed cadence. Keep
    // the exact radius and tick in one byte, including for late joins.
    for(int i=0;i<int(HeavyPits.size());++i)if(c.radius==HeavyPits[i])
    {
        out.U8(32+i*HeavyShells+c.tick/HeavyInterval);
        return;
    }
    for(int i=0;i<int(ShellPits.size());++i)if(c.radius==ShellPits[i])
    {
        out.U8(8+i*Shells+c.tick/MortarInterval);
        return;
    }
    out.U8((c.radius>4.?4:0)+c.tick/Interval);
}
Crater Hole(Reader& in)
{
    const auto v=Horizontal(in);
    const int flags=in.U8();
    const auto& b=Block(Tenements,true);
    if(v.x<b.west || v.x>b.east || std::abs(v.y)>b.depth)in.ok=false;
    if(flags>=32 && flags<32+int(HeavyPits.size())*HeavyShells)
        return {v,HeavyPits[(flags-32)/HeavyShells],((flags-32)%HeavyShells)*HeavyInterval};
    if(flags>=8 && flags<8+int(ShellPits.size())*Shells)
        return {v,ShellPits[(flags-8)/Shells],((flags-8)%Shells)*MortarInterval};
    if(flags>4)in.ok=false;
    return {v,flags&4?4.64:3.11,(flags&3)*Interval};
}
}
void WriteHouses(Writer& out,const HouseTrial& run,const Round& state)
{
    out.U32(run.seed);
    const auto& area=run.house;
    out.U8(area.goal);out.U8(area.owner+1);out.U8(area.taking+1);out.U16(area.ticks);
    for(int t=0;t<2;++t)
    {
        out.U8(area.bodies[t]);out.U8(run.flights[t]);out.U16(run.airWait[t]);
        out.U8(run.barrages[t]);out.U16(run.barrageWait[t]);
    }
    int spent=0;
    for(int i=0;i<Players;++i)if(run.chargeUsed[i])spent|=1<<i;
    out.U8(spent);out.U8(run.releaseCharge);
    for(int i=0;i<Players;++i)
    {
        const auto& fit=run.planting[i];
        out.U8(fit.ticks);
        if(fit.ticks){out.Pos(fit.mark.point);out.Pos(fit.mark.normal,10000.);}
        const auto& p=state.men[i];
        if(std::lround(p.height*1000.)<std::lround(LowHeight*1000.))
        {
            const auto& h=p.support;
            for(double v:{h.hip,h.head,h.knee[0],h.knee[1],h.ankle[0],h.ankle[1]})
                out.U8(int(std::lround(Clamp(v,-1.27,1.27)*100.)));
        }
    }
    out.U8(run.orders);
    for(const auto side:Both)
    {
        const auto& home=run.structures[side];
        const bool active=run.busy && run.target.side==side;
        out.U8(active?run.beforeCount:home.count);
        Bits(out,active?home.lost&~run.failure.changed:home.lost);
    }
    out.U32(run.busy?run.failure.carriage.before:run.tram);
    size_t settled=run.craters.size();
    if(run.busy)for(const auto& c:run.failure.cuts)if(run.elapsed>=c.tick)--settled;
    out.U8(int(settled));
    for(size_t i=0;i<settled;++i)Hole(out,run.craters[i]);
    out.U8(run.busy?run.author+1:0);
    if(!run.busy)return;
    const auto& f=run.failure;
    const auto& s=f.strike;
    static_assert(HouseTrial::Lead>=HouseTrial::ArtilleryWarning);
    out.U16(run.elapsed+HouseTrial::Lead);
    out.U8(int(s.source));out.U8(s.side);
    out.Pos(s.point);out.Pos(s.normal,10000.);out.Pos(s.order);out.Pos(s.dive,10000.);
    for(int i=1;i<s.Count();++i)out.Pos(s.At(i));
    out.U8(f.end.count);
    Bits(out,f.changed);
    for(int i=0;i<Amount;++i)if(f.changed[i])out.U16(f.detaches[i]);
    out.U32(f.carriage.added);
    for(int i=0;i<Tram::Count;++i)if(Tram::Gone(f.carriage.added,i))out.U16(f.carriage.tick[i]);
    out.U8(int(f.cuts.size()));
    for(const auto& cut:f.cuts)Hole(out,cut);
}

bool ReadHouses(Reader& in,HouseFrame& frame,Round& state)
{
    frame.seed=in.U32();
    auto& area=frame.control;
    const int goal=in.U8();
    area.owner=in.U8()-1;area.taking=in.U8()-1;area.ticks=in.U16();
    if(!frame.seed || goal>=HouseCount || area.owner>1 || area.taking>1 || area.ticks>=Occupation::Hold)return false;
    area.goal=House(goal);
    int support=0;
    for(int t=0;t<2;++t)
    {
        area.bodies[t]=in.U8();frame.flights[t]=in.U8();frame.airWait[t]=in.U16();
        frame.barrages[t]=in.U8();frame.barrageWait[t]=in.U16();
        if(area.bodies[t]>Players/2 || frame.flights[t]>HouseTrial::AirLimit || frame.barrages[t]>HouseTrial::BarrageLimit ||
            frame.airWait[t]>HouseTrial::SupportDelay || frame.barrageWait[t]>HouseTrial::SupportDelay ||
            (frame.flights[t]==HouseTrial::AirLimit && frame.airWait[t]) ||
            (frame.barrages[t]==HouseTrial::BarrageLimit && frame.barrageWait[t]))return false;
        support+=frame.flights[t]+frame.barrages[t];
    }
    frame.spent=in.U8();frame.release=in.U8();
    if(frame.spent>=16 || frame.release>=64)return false;
    for(int i=0;i<Players;++i)
    {
        auto& p=state.men[i];
        p.fastening=in.U8();
        if(p.fastening)
        {
            if(!HouseTrial::Carries(i) || p.fastening>=Planting::Duration)return false;
            p.fixture=in.Pos();frame.normals[i]=in.Pos(10000.);
        }
        if(std::lround(p.height*1000.)<std::lround(LowHeight*1000.))
        {
            auto& h=p.support;
            for(double* v:{&h.hip,&h.head,&h.knee[0],&h.knee[1],&h.ankle[0],&h.ankle[1]})
                *v=int8_t(in.U8())*.01;
        }
    }
    frame.orders=in.U8();
    if(frame.orders>MaxOrders || int(std::popcount(frame.spent))+support!=frame.orders)return false;
    frame.baseline=Structures(frame.seed);
    for(auto& home:frame.baseline)
    {
        home.count=in.U8();
        if(home.count>uint32_t(frame.orders))return false;
        home.lost=Bits(in);
    }
    frame.tram=in.U32();
    if((frame.tram&~Tram::All) || (frame.tram && !frame.orders))return false;
    const int count=in.U8();
    if(count>MaxHoles || !in.ok)return false;
    frame.holes.resize(count);
    for(auto& c:frame.holes)c=Hole(in);
    frame.author=in.U8()-1;
    frame.busy=frame.author>=0;
    if(!frame.busy)return in.ok;
    if(!frame.orders || frame.author>=Players)return false;
    frame.elapsed=in.U16()-HouseTrial::Lead;
    const int type=in.U8(),side=in.U8();
    if(type>int(Source::Artillery) || side>=HouseCount)return false;
    auto& f=frame.damage;
    auto& s=f.strike;
    s.source=Source(type);s.side=House(side);
    if(s.source==Source::Charge)
    {
        if(!(frame.spent&(1u<<frame.author)) || frame.elapsed< -HouseTrial::Fuse)return false;
    }
    else if(Class(frame.author)!=Leader)return false;
    else if(IsBarrage(s.source))
    {
        if(!frame.barrages[Team(frame.author)] || frame.elapsed< -HouseTrial::Warning(s.source))return false;
    }
    else if(!frame.flights[Team(frame.author)])return false;
    s.point=in.Pos();s.normal=in.Pos(10000.);s.order=in.Pos();s.dive=in.Pos(10000.);
    for(int i=1;i<s.Count();++i)s.tail[i-1]=in.Pos();
    f.end=frame.baseline[side];f.end.count=in.U8();
    if(f.end.count>uint32_t(frame.orders))return false;
    f.changed=Bits(in);
    if((f.end.lost&f.changed).any())return false;
    f.end.lost|=f.changed;
    for(int i=0;i<Amount;++i)if(f.changed[i])
    {
        f.detaches[i]=in.U16();
        if(f.detaches[i]>s.LastImpact()+5*TickRate)return false;
        f.last=std::max(f.last,f.detaches[i]);
    }
    f.carriage.before=frame.tram;
    f.carriage.added=in.U32();
    if(f.carriage.added&(~Tram::All|frame.tram))return false;
    for(int i=0;i<Tram::Count;++i)if(Tram::Gone(f.carriage.added,i))
    {
        const int t=in.U16();
        if(t>s.LastImpact() || t%s.Gap())return false;
        f.carriage.tick[i]=t;
        f.last=std::max(f.last,t);
    }
    const int cuts=in.U8();
    if(cuts>(s.source==Source::Charge?0:s.Count()) || count+cuts>MaxHoles || frame.elapsed>=f.FinishTick() || !in.ok)return false;
    f.cuts.resize(cuts);
    int last=-1;
    for(auto& c:f.cuts)
    {
        c=Hole(in);
        const auto kind=c.radius<2.?Source::Mortars:c.radius<3.?Source::Artillery:c.radius<4.?Source::Pass:Source::Dive;
        if(c.tick<=last || c.tick>s.LastImpact() || s.source!=kind ||
            c.tick%s.Gap()!=0 || (c.spot-s.At(c.tick/s.Gap())).FlatSq()>.001)return false;
        last=c.tick;
    }
    return in.ok;
}

void HouseFrame::Restore(HouseTrial& replica,const Round& state) const
{
    replica.live=true;
    replica.seed=seed;
    replica.house=control;
    replica.orders=orders;
    replica.busy=busy;
    replica.releaseCharge=release;
    for(int i=0;i<Players;++i)
    {
        replica.chargeUsed[i]=HouseTrial::Carries(i) && (spent&(1u<<i))!=0;
        replica.planting[i].ticks=state.men[i].fastening;
        replica.planting[i].mark.point=state.men[i].fixture;
        replica.planting[i].mark.normal=normals[i];
    }
    for(int t=0;t<2;++t)
    {
        replica.barrages[t]=barrages[t];replica.barrageWait[t]=barrageWait[t];
        replica.flights[t]=flights[t];replica.airWait[t]=airWait[t];
    }
    replica.structures=baseline;
    replica.craters=holes;
    replica.tram=busy?damage.carriage.At(elapsed):tram;
    if(!busy)return;
    replica.elapsed=elapsed;
    replica.author=author;
    replica.target=damage.strike;
    replica.failure=damage;
    const auto side=damage.strike.side;
    replica.beforeCount=baseline[side].count;
    if(elapsed>=0)
    {
        auto& home=replica.structures[side];
        home.count=damage.end.count;
        home.lost|=damage.At(elapsed);
        for(const auto& c:damage.cuts)if(c.tick<=elapsed)replica.craters.push_back(c);
    }
}
}
