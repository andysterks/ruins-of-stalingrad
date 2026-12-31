#include "Play/Wire.h"
#include "Play/HouseWire.h"

namespace Volga::Play::Wire
{
void Encode(Writer& out,const Input& cmd,bool houses)
{
    out.U8(Move);
    out.U32(cmd.serial);out.U32(cmd.seen);
    out.Coord(Wrap(cmd.yaw),10000.);out.Coord(cmd.pitch,10000.);
    out.U8(int(std::lround(Clamp(cmd.forward,-1.,1.)*127.)));
    out.U8(int(std::lround(Clamp(cmd.strafe,-1.,1.)*127.)));
    out.U16(cmd.held);out.U16(cmd.tap);
    if(houses){out.U8(int(cmd.air));out.Coord(cmd.mark.x);out.Coord(cmd.mark.y);}
}
bool Decode(std::span<const uint8_t> bytes,Input& cmd,bool houses)
{
    Reader in{bytes};
    if(bytes.size()!=size_t(houses?HouseInputSize:InputSize) || in.U8()!=Move)return false;
    cmd.serial=in.U32();cmd.seen=in.U32();
    cmd.yaw=Wrap(in.Coord(10000.));cmd.pitch=Clamp(in.Coord(10000.),-1.492,1.492);
    cmd.forward=Clamp(int8_t(in.U8())/127.,-1.,1.);
    cmd.strafe=Clamp(int8_t(in.U8())/127.,-1.,1.);
    cmd.held=uint16_t(in.U16()&(houses?511:255));
    cmd.tap=uint16_t(in.U16());
    cmd.air=AirRequest::None;cmd.mark={};
    if(houses)
    {
        const int request=in.U8();
        if(request>int(AirRequest::MapArtillery))return false;
        cmd.air=AirRequest(request);
        cmd.mark={in.Coord(),in.Coord(),0.};
        const auto& area=Block(Tenements,true);
        if(cmd.mark.x<area.west || cmd.mark.x>area.east || std::abs(cmd.mark.y)>area.depth)return false;
    }
    return in.End();
}
namespace
{
void WriteMan(Writer& out,const Man& p)
{
    out.Pos(p.pos,200.);out.Pos(p.velocity,1000.);
    out.Coord(p.yaw,10000.);out.Coord(p.pitch,10000.);
    out.Coord(p.lean,1000.);out.Unit8(p.leanRoom);
    out.Coord(p.height,1000.);out.Coord(p.stride,10000.);out.Unit8(p.nose);
    out.Unit8(p.aim);out.Unit8(p.breath);
    out.Coord(p.pitchKick,30000.);out.Coord(p.yawKick,30000.);
    out.Time(p.cooldown);out.Time(p.change);out.Time(p.load);out.Time(p.arm);
    out.Time(p.aid);out.Time(p.lastShot);out.Time(p.lastHit);
    out.Time(p.knocked);out.Time(p.protection);out.Unit8(p.suppressed);out.Time(p.markWait);
    out.U8(p.stance);out.U8(p.kit);out.U8(p.hp);
    for(int n:p.ammo)out.U8(n);
    for(int n:p.reserve)out.U16(n);
    out.U16(p.spawn);
    out.U16(int(p.grounded)|int(p.running)<<1|int(p.duck)<<2|int(p.flat)<<3|int(p.steady)<<4|int(p.dressing)<<5|
        int(p.throwing)<<6|int(p.underhand)<<7|int(p.preferHome)<<8|int(p.Climbing())<<9|
        p.fireGrace<<10|p.loadGrace<<13);
    if(p.Climbing()){out.Pos(p.climbFrom);out.Pos(p.climbTo);out.Time(p.climb);out.Time(p.climbLength);}
}
void ReadMan(Reader& in,Man& p)
{
    p.pos=in.Pos(200.);p.velocity=in.Pos(1000.);
    p.yaw=in.Coord(10000.);p.pitch=in.Coord(10000.);
    p.lean=in.Coord(1000.);p.leanRoom=in.Unit8();
    p.height=in.Coord(1000.);p.stride=in.Coord(10000.);p.nose=in.Unit8();
    p.aim=in.Unit8();p.breath=in.Unit8();
    p.pitchKick=in.Coord(30000.);p.yawKick=in.Coord(30000.);
    p.cooldown=in.Time();p.change=in.Time();p.load=in.Time();p.arm=in.Time();
    p.aid=in.Time();p.lastShot=in.Time();p.lastHit=in.Time();
    p.knocked=in.Time();p.protection=in.Time();p.suppressed=in.Unit8();p.markWait=in.Time();
    p.stance=in.U8();p.kit=in.U8();p.hp=in.U8();
    for(auto& n:p.ammo)n=in.U8();
    for(auto& n:p.reserve)n=in.U16();
    p.spawn=in.U16();
    const int flags=in.U16();
    p.grounded=flags&1;p.running=flags&2;p.duck=flags&4;p.flat=flags&8;p.steady=flags&16;
    p.dressing=flags&32;p.throwing=flags&64;p.underhand=flags&128;p.preferHome=flags&256;
    p.fireGrace=(flags>>10)&7;p.loadGrace=(flags>>13)&7;
    p.climb=p.climbLength=0.;
    if(flags&512)
    {
        p.climbFrom=in.Pos();p.climbTo=in.Pos();p.climb=in.Time();p.climbLength=in.Time();
        if(p.climbLength<=0. || p.climbLength>1.21) in.ok=false;
    }
    if(p.stance>Prone || p.kit>=EquipmentCount || p.hp>100 || p.height<.402 || p.height>2.)in.ok=false;
}
}
void Encode(Writer& out,const Round& state,const std::array<uint32_t,Players>& acks,const Events& events,const HouseTrial* houses)
{
    out.data.reserve(896);
    out.U8(Frame);out.U8(houses?HouseVersion:Version);out.U8(state.phase);out.U8(state.map);
    out.U32(state.tick);out.Time(state.clock);out.U8(state.winner+1);
    out.U8(state.parcel);out.U8(state.carrier+1);out.Pos(state.bag);
    out.Time(state.loose);out.Time(state.refresh);out.Time(state.pulse);
    for(int i=0;i<Players;++i)
    {
        const auto& stats=state.stats[i];
        out.U32(acks[i]);
        out.U16(stats.kills);out.U16(stats.deaths);out.U8(stats.delivered);out.U16(stats.assists);
        WriteMan(out,state.men[i]);
    }
    for(const auto& team:state.teams)
    {
        out.U8(team.bank);out.U8(team.score);out.U8(team.mortarSpent);
        const auto& wire=team.wire;
        out.Pos(wire.pos);out.U8(wire.hp);out.U8(wire.uses);out.Time(wire.lock);out.U8(wire.jammed);
        for(const auto& sig:{team.ping,team.trace}){out.Pos(sig.pos);out.Time(sig.duration);out.U8(sig.author+2);}
        const auto& call=team.call;
        out.Pos(call.target);out.Time(call.delay);out.Time(call.cool);
        out.U8(call.kind);out.U8(call.barrage);
    }
    for(const auto& g:state.charges)
    {
        out.Time(g.time>0.?std::max(.01,g.time):0.);
        if(g.time>.0){out.Pos(g.pos);out.Pos(g.velocity,1000.);out.U8(g.owner);out.U8(g.rest);}
    }
    for(const auto& f:state.clouds)
    {
        out.Time(f.time>0.?std::max(.01,f.time):0.);
        if(f.time>.0)out.Pos(f.pos);
    }
    out.U8(int(std::min<size_t>(events.size(),192)));
    for(size_t j=0;j<events.size() && j<192;++j)
    {
        const auto& e=events[j];
        out.U8(int(e.what));out.U8(e.from+1);out.U8(e.to+1);out.U8(e.detail+1);
        out.U32(uint32_t(e.extra));out.Pos(e.spot);out.Pos(e.direction,1000.);out.Time(e.strength);
    }
    if(houses)WriteHouses(out,*houses,state);
}
bool Decode(std::span<const uint8_t> bytes,Message& sample)
{
    Reader in{bytes};
    if(bytes.size()>MaxFrame || in.U8()!=Frame)return false;
    const int version=in.U8();
    if(version!=Version && version!=HouseVersion)return false;
    sample.house.reset();
    auto& state=sample.round;
    state.tramStarts=version==HouseVersion;
    state.phase=in.U8();state.map=in.U8();
    state.tick=in.U32();state.clock=in.Time();state.winner=in.U8()-1;
    state.parcel=in.U8();state.carrier=in.U8()-1;state.bag=in.Pos();
    state.loose=in.Time();state.refresh=in.Time();state.pulse=in.Time();
    if(state.phase>Victory || state.map>=DistrictCount || state.winner>1 || state.parcel>=3 || state.carrier>=Players)return false;
    for(int i=0;i<Players;++i)
    {
        auto& stats=state.stats[i];
        sample.ack[i]=in.U32();
        stats.kills=in.U16();stats.deaths=in.U16();stats.delivered=in.U8();stats.assists=in.U16();
        ReadMan(in,state.men[i]);
        state.men[i].fastening=0;state.men[i].fixture={};state.men[i].support={};
    }
    for(auto& team:state.teams)
    {
        team.bank=in.U8();team.score=in.U8();team.mortarSpent=in.U8()!=0;
        auto& wire=team.wire;
        wire.pos=in.Pos();wire.hp=in.U8();wire.uses=in.U8();wire.lock=in.Time();wire.jammed=in.U8()!=0;
        for(auto* s:{&team.ping,&team.trace})
        {
            s->pos=in.Pos();s->duration=in.Time();s->author=in.U8()-2;
            if(s->author>=Players)in.ok=false;
        }
        auto& call=team.call;
        call.target=in.Pos();call.delay=in.Time();call.cool=in.Time();call.kind=in.U8();call.barrage=in.U8();
        if(call.kind>=EquipmentCount)in.ok=false;
    }
    for(auto& g:state.charges)
    {
        g.time=in.Time();
        if(g.time>0.)
        {
            g.pos=in.Pos();g.velocity=in.Pos(1000.);g.owner=in.U8();g.rest=in.U8()!=0;
            if(g.owner>=Players)in.ok=false;
        }
    }
    for(auto& f:state.clouds){f.time=in.Time();if(f.time>0.)f.pos=in.Pos();}
    const int count=in.U8();
    if(count>192 || !in.ok)return false;
    sample.effects.clear();
    for(int j=0;j<count;++j)
    {
        Event e;
        e.what=Kind(in.U8());e.from=in.U8()-1;e.to=in.U8()-1;e.detail=in.U8()-1;
        e.extra=int(in.U32());e.spot=in.Pos();e.direction=in.Pos(1000.);e.strength=in.Time();
        if(e.what>Kind::ImpactBody || e.from>=Players || e.to>=Players+2 || !in.ok)return false;
        if(e.what==Kind::Fired && (e.detail<0 || e.detail>=Frag))return false;
        if((e.what==Kind::Hit || e.what==Kind::Knockout) && (e.to<0 || e.to>=Players || e.detail>=PieceCount))return false;
        sample.effects.push_back(e);
    }
    if(state.tramStarts)
    {
        if(state.map!=Tenements || !in.ok || state.carrier!=-1)return false;
        sample.house=std::make_shared<HouseFrame>();
        if(!ReadHouses(in,*sample.house,state))return false;
    }
    return in.End();
}
}
