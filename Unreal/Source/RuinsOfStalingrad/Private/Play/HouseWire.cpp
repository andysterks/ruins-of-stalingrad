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
    for(const auto& home:run.structures)
    {
        out.U8(home.count);
        Bits(out,home.lost);
    }
    out.U32(run.tram);
    out.U8(int(run.craters.size()));
    for(const auto& c:run.craters)Hole(out,c);
    out.U8(run.Active());
    for(int n=0;n<run.Active();++n)
    {
        const auto& shot=run.StrikeAt(n);
        out.U8(shot.number);out.U8(shot.author);
        const auto& f=shot.failure;
        const auto& s=f.strike;
        static_assert(HouseTrial::Lead>=HouseTrial::ArtilleryWarning);
        out.U16(shot.elapsed+HouseTrial::Lead);
        out.U8(int(s.source));out.U8(s.side);
        out.Pos(s.point);out.Pos(s.normal,10000.);out.Pos(s.order);out.Pos(s.dive,10000.);
        for(int i=1;i<s.Count();++i)out.Pos(s.At(i));
        out.U8(f.end.count);
        Bits(out,f.end.lost);
        Bits(out,f.changed);
        out.U16(f.last);
        for(int i=0;i<Amount;++i)if(f.changed[i])out.U16(f.detaches[i]);
        out.U32(f.carriage.before);out.U32(f.carriage.added);
        for(int i=0;i<Tram::Count;++i)if(Tram::Gone(f.carriage.added,i))out.U16(f.carriage.tick[i]);
        out.U8(int(f.cuts.size()));
        for(const auto& cut:f.cuts)Hole(out,cut);
    }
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
    const int active=in.U8();
    if(active>HouseTrial::MaxActive || active>frame.orders || !in.ok)return false;
    frame.active.resize(active);
    std::array<Mask,HouseCount> claimed{};
    Tram::Mask claimedCar=0;
    unsigned used=0;
    int previous=0,holes=count;
    for(auto& shot:frame.active)
    {
        shot.busy=true;
        shot.number=in.U8();shot.author=in.U8();
        if(shot.number<=previous || shot.number>frame.orders || shot.author>=Players)return false;
        previous=shot.number;
        unsigned bit=1u<<shot.author;
        shot.elapsed=in.U16()-HouseTrial::Lead;
        const int type=in.U8(),side=in.U8();
        if(type>int(Source::Artillery) || side>=HouseCount)return false;
        auto& f=shot.failure;
        auto& s=f.strike;
        s.source=Source(type);s.side=House(side);
        if(s.source==Source::Charge)
        {
            if(!(frame.spent&(1u<<shot.author)) || shot.elapsed< -HouseTrial::Fuse)return false;
        }
        else if(Class(shot.author)!=Leader)return false;
        else if(IsBarrage(s.source))
        {
            bit<<=6;
            if(!frame.barrages[Team(shot.author)] || shot.elapsed< -HouseTrial::Warning(s.source))return false;
        }
        else
        {
            bit<<=12;
            if(!frame.flights[Team(shot.author)])return false;
        }
        if(used&bit)return false;
        used|=bit;
        s.point=in.Pos();s.normal=in.Pos(10000.);s.order=in.Pos();s.dive=in.Pos(10000.);
        for(int i=1;i<s.Count();++i)s.tail[i-1]=in.Pos();
        f.end=frame.baseline[side];f.end.count=in.U8();
        if(f.end.count>uint32_t(frame.orders))return false;
        f.end.lost=Bits(in);
        f.changed=Bits(in);
        f.last=in.U16();
        if((f.changed&~f.end.lost).any() || (claimed[side]&f.changed).any() || f.last>s.LastImpact()+5*TickRate)return false;
        claimed[side]|=f.changed;
        for(int i=0;i<Amount;++i)if(f.changed[i])
        {
            f.detaches[i]=in.U16();
            if(f.detaches[i]>f.last)return false;
        }
        if((frame.baseline[side].lost&f.changed)!=f.At(shot.elapsed))return false;
        f.carriage.before=in.U32();
        f.carriage.added=in.U32();
        if((f.carriage.before&~Tram::All) || (f.carriage.added&(~Tram::All|f.carriage.before|claimedCar)))return false;
        claimedCar|=f.carriage.added;
        for(int i=0;i<Tram::Count;++i)if(Tram::Gone(f.carriage.added,i))
        {
            const int t=in.U16();
            if(t>f.last || t>s.LastImpact() || t%s.Gap() || Tram::Gone(frame.tram,i)!=(t<=shot.elapsed))return false;
            f.carriage.tick[i]=t;
        }
        const int cuts=in.U8();
        if(cuts>(s.source==Source::Charge?0:s.Count()) || shot.elapsed>=f.FinishTick() || !in.ok)return false;
        f.cuts.resize(cuts);
        int last=-1;
        for(auto& c:f.cuts)
        {
            c=Hole(in);
            const auto kind=c.radius<2.?Source::Mortars:c.radius<3.?Source::Artillery:c.radius<4.?Source::Pass:Source::Dive;
            if(c.tick<=last || c.tick>s.LastImpact() || s.source!=kind ||
                c.tick%s.Gap()!=0 || (c.spot-s.At(c.tick/s.Gap())).FlatSq()>.001)return false;
            last=c.tick;
            if(c.tick>shot.elapsed && ++holes>MaxHoles)return false;
        }
        shot.target=s;
    }
    return in.ok;
}

void HouseFrame::Restore(HouseTrial& replica,const Round& state) const
{
    replica.live=true;
    replica.seed=seed;
    replica.house=control;
    replica.orders=orders;
    replica.time=int(state.tick);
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
    replica.tram=tram;
    // Preserve in-flight cosmetic fragments by order serial, even when
    // a short strike finishes ahead of an earlier, longer bombardment.
    std::array<std::vector<Brick>,HouseTrial::MaxActive> pieces;
    for(int i=0;i<replica.Active();++i)
    {
        auto& prior=replica.StrikeAt(i);
        for(size_t j=0;j<active.size();++j)if(active[j].number==prior.number)
            pieces[j]=std::move(prior.bricks);
    }
    replica.busy=!active.empty();
    replica.concurrent.resize(active.empty()?0:active.size()-1);
    for(size_t i=0;i<active.size();++i)
    {
        auto& shot=replica.StrikeAt(int(i));
        shot=active[i];
        shot.bricks=std::move(pieces[i]);
        for(auto& b:shot.bricks)if(b.piece>=0 && !shot.failure.changed[b.piece])b.spent=true;
    }
}
}
