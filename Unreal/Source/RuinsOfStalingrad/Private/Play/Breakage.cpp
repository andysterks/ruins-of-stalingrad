#include "Play/Breakage.h"

namespace Volga::Breakage
{
House DrawHouse(uint32_t seed)
{
    // Keep the draw independent of the damage, bots and cosmetic streams.
    Random draw{(seed*0x9512b8adu)^0x59122fe5u};
    draw.Unit();
    return draw.Unit()<.5 ? West17:East16;
}
Houses Structures(uint32_t seed)
{
    return {State{seed},State{(seed^0x78b1596fu)*0x794659d5u}};
}
Mask Failure::At(int tick) const
{
    Mask result=0;
    for(int i=0;i<Amount;++i)
        if(changed[i] && tick>=detaches[i])result.set(i);
    return result;
}
std::vector<StepChange> Failure::Timeline() const
{
    // The first shower lands after half a second. A delayed secondary
    // collapse gets its own pile, with no cover under an intact facade.
    std::vector<StepChange> frames;
    if(!Broke() && cuts.empty())return frames;
    auto tram=carriage.before;
    State walls=end;
    walls.lost&=~changed;
    auto ground=walls;
    const bool barrage=IsBarrage(strike.source);
    const int first=barrage?last+27:strike.LastImpact()+27;
    const int final=std::max(strike.LastImpact(),last>=first?last+27:first);
    for(int tick=0;tick<=final;++tick)
    {
        auto before=walls.lost;
        auto piles=ground.lost;
        walls.lost|=At(tick);
        if(tick==first || tick==final)ground=walls;
        const bool crater=std::any_of(cuts.begin(),cuts.end(),[tick](const Crater& c){return tick==c.tick;});
        const auto next=carriage.At(tick);
        if(before!=walls.lost || piles!=ground.lost || crater || tram!=next)
            frames.push_back({tick,walls,ground,crater,next});
        tram=next;
    }
    return frames;
}
bool Failure::Crushes(Vec feet,int tick) const
{
    if(!OnBuilding(strike.side,feet) && !OnFront(strike.side,feet))return false;
    feet=Orient(strike.side,feet);
    const int n=Nearest(feet.x);
    const auto row=RowAt(feet.y);
    const auto released=[&](Tier part,int delay)
    {
        return New(n,part,row) && tick==detaches[Id(n,part,row)]+delay;
    };
    if(feet.y>-12.12)return released(Balcony,feet.z>2.4?4:28);
    if(feet.z>2.42)return released(Roof,24) || released(Deck,5);
    return released(Deck,24) || (std::abs(feet.y-Center(row))<.52 && released(Lower,5));
}
namespace
{
// Independent of attack count and the cosmetic stream. The two sides of a
// window share some structure, so cracks tend to run along a weak stretch.
double Integrity(uint32_t seed,int n)
{
    Random rng{(seed+uint32_t(0x957cf539u*(n+15)))*0x7189f537u};
    rng.Unit();rng.Unit();
    return rng.Unit();
}
}
Failure Resolve(State old,Target hit,Tram::Mask previous)
{
    Failure f;
    f.strike=hit;
    f.end=old;
    f.carriage=StrikeCar(previous,hit);
    for(int t:f.carriage.tick)f.last=std::max(t,f.last);
    const bool anchored=hit.support>=0 && hit.support<Amount && !old.lost[hit.support] &&
        (hit.source==Source::Charge || hit.source==Source::Dive);
    // A miss carves the actual pavement on that bomb's impact tick.
    // A hit on a roof, a tram or a spawn pad does not dig through it.
    if(!anchored && hit.source!=Source::Charge)for(int i=0;i<hit.Count();++i)
    {
        const Vec p=hit.At(i);
        const auto& map=Block(Tenements,true);
        if(p.z>.49 || p.z< -2.6 || OnBuilding(hit.side,p) ||
            std::abs(p.x)>map.east-.24 || std::abs(p.y)>map.depth-.24)continue;
        if((p-map.Home(0)).FlatSq()<Square(5.78) || (p-map.Home(1)).FlatSq()<Square(5.78))continue;
        if(IsBarrage(hit.source) && (OnBuilding(West17,p.Flat()) || OnBuilding(East16,p.Flat())))continue;
        // Light rounds leave a shallow cup in the street. Vary the size
        // independently of ignition timing and the structural damage roll.
        const auto size=(old.seed^(0x275045ecu*old.count+uint32_t(i)*0x3c6ef35fu))%ShellPits.size();
        const double radius=hit.source==Source::Artillery?HeavyPits[size]:
            hit.source==Source::Mortars?ShellPits[size]:hit.source==Source::Pass?3.11:4.64;
        f.cuts.push_back({p.Flat(),radius,i*hit.Gap()});
    }
    if(!anchored && hit.source!=Source::Pass && !IsBarrage(hit.source) && !OnBuilding(hit.side,hit.point))
    {
        ++f.end.count; // A valid blast can leave the entire structure intact.
        return f;
    }
    const Vec point=Orient(hit.side,hit.point);
    auto row=anchored?RowOf(hit.support):RowAt(point.y);
    const int center=anchored?Bay(hit.support):Nearest(point.x);
    const double offset=Clamp(point.x/Width-center,-.5,.5);
    const bool dive=hit.source==Source::Dive;
    auto lose=[&](int n,Tier l,int tick){
        if(!InBlock(n)||old.Gone(n,l,row)||(l==Balcony&&(row!=Street||!HasPorch(n))))return;
        const int id=Id(n,l,row);
        auto& time=f.detaches[id];
        time=f.changed[id]?std::min(tick,time):tick;
        f.changed.set(id);
    };
    // Loss of a room releases whatever it supported. The porch can pull
    // free alone. A hole under a lintel need not cost an entire floor.
    auto room=[&](int n,int tick,bool floor,bool street){
        lose(n,Balcony,tick+3);
        lose(n,Room,tick);
        lose(n,Roof,tick+4);
        if(floor)lose(n,Deck,tick+6);
        if(street)lose(n,Lower,tick+10);
    };
    const auto integrity=[&](int n){return Integrity(old.seed^(0xc863e221u*uint32_t(row)),n);};
    const double support=integrity(center);
    if(hit.source==Source::Mortars)
    {
        // An intact roof shields the upper floor. One weakened bay can
        // fail when a round actually lands there. A street miss cannot
        // damage a room by proximity or cause a chain reaction.
        for(int i=0;i<hit.Count();++i)
        {
            const Vec impact=hit.At(i);
            if(!OnBuilding(hit.side,impact))continue;
            const Vec local=Orient(hit.side,impact);
            row=RowAt(local.y);
            const int n=Nearest(local.x);
            if(old.Gone(n,Deck,row))continue;
            if(old.Gone(n,Lower,row))room(n,i*hit.Gap(),true,false);
            else if(old.Gone(n,Roof,row) && !old.Gone(n,Room,row))
            {
                lose(n,Room,i*hit.Gap());
                lose(n,Balcony,i*hit.Gap());
            }
            if(f.changed.any())break;
        }
    }
    else if(hit.source==Source::Artillery)
    {
        // An actual contact opens the roof. A subsequent shell on a
        // weakened span can bring it down. Street hits never snap to a bay.
        for(int i=0;i<hit.Count();++i)
        {
            if(!OnBuilding(hit.side,hit.At(i)))continue;
            const auto p=Orient(hit.side,hit.At(i));
            row=RowAt(p.y);
            const int n=Nearest(p.x),tick=i*hit.Gap();
            const auto gone=[&](Tier tier){return old.Gone(n,tier,row) || f.changed[Id(n,tier,row)];};
            if(gone(Deck))continue;
            if(gone(Lower) || gone(Roof))room(n,tick,true,false);
            else
            {
                lose(n,Roof,tick);
                if(integrity(n)<.46)lose(n,Room,tick);
                if(f.New(n,Room,row))lose(n,Balcony,tick);
            }
        }
    }
    else if(hit.source==Source::Pass)
    {
        // Small bombs can strip a roof or an upper room. No progressive
        // failure across bays and no loss of the ground-floor approaches.
        for(int i=0;i<hit.Count();++i)
        {
            const Vec site=hit.At(i);
            if(!OnBuilding(hit.side,site))continue;
            row=RowAt(Orient(hit.side,site).y);
            const int n=Nearest(Orient(hit.side,site).x);
            const int tick=i*Interval;
            lose(n,Roof,tick);
            lose(n,Balcony,tick);
            if(integrity(n)<.24 || old.Gone(n,Roof,row))lose(n,Room,tick);
        }
    }
    else if(dive)
    {
        const bool cracked=anchored||old.Gone(center,Roof,row)||old.Gone(center,Lower,row);
        lose(center,Roof,0);
        room(center,2,cracked||support<.81,cracked||support<.48);
        for(int side:{-1,1})
        {
            // Preserve a hard direct hit but carry less damage to adjacent bays.
            double energy=.785+.48*side*offset-.62*support;
            int t=2;
            for(int k=1;k<=3;++k)
            {
                const int n=center+side*k;
                if(!InBlock(n))break;
                const double strength=integrity(n);
                const double strain=energy-.64*strength+(old.Gone(n,Lower,row)?.27:0.);
                if(strain<.015)break;
                const bool hang=strain<.59 && strength>.29;
                t+=hang?24+int(strength*39):3+int(strength*8);
                lose(n,Balcony,t);
                lose(n,Roof,t+2);
                if(strain>.275)room(n,t+4,strain>.488,strain>.736);
                energy-=.37+strength*.25;
            }
        }
    }
    else if(anchored)
    {
        // Attaching to the torn end of a beam breaks its remaining
        // support, even when the hit point is over an already empty bay.
        switch(Level(hit.support))
        {
        case Lower:lose(center,Lower,0);break;
        case Balcony:lose(center,Balcony,0);break;
        case Roof:lose(center,Roof,0);break;
        case Room:room(center,0,false,false);break;
        case Deck:room(center,0,true,false);break;
        default:break;
        }
    }
    else
    {
        // Both faces of a shared floor plate belong to the same section.
        // A placement on the floor below the corridor attacks the span
        // overhead. The terrain underneath stays continuous.
        if(point.z>=3.055 && point.z<=3.395)
            room(center,0,true,false);
        else if(point.z>=6.32)
            lose(center,Roof,0);
        else if(row==Hall && point.z<2.65)
            room(center,9,true,true);
        else if(point.z<2.65 && !old.Gone(center,Lower,row))
        {
            lose(center,Lower,0);
            if(support<.16)lose(center,Balcony,17);
            if(support<.065 || old.Gone(center,Roof,row))room(center,58,true,false);
        }
        else if(row==Street && point.y>-12.05 && HasPorch(center) && !old.Gone(center,Balcony,row))
            lose(center,Balcony,0);
        else
        {
            const bool deck=point.z<3.55 || old.Gone(center,Lower,row) || support<.35;
            room(center,0,deck,false);
        }
        // A column cut exactly down a partition must not leave a thin
        // half-wall on the far side of the seam.
        if(std::abs(offset)>.425 && point.y<Face-.38 && point.y>Back+.38)
        {
            const int neighbor=center+(offset<0.?-1:1);
            if(point.z<2.65)lose(neighbor,Lower,2);
            else if(point.z<6.32)room(neighbor,2,point.z<3.55,false);
            else lose(neighbor,Roof,2);
        }
    }
    // Re-check supports against the damage from *all* orders. One intact
    // lintel may bridge a single opening. Adjacent openings lose at least
    // their weaker span, and a floor with no bearing on either side falls.
    // Evaluate from a snapshot so left-to-right iteration cannot bias it.
    if(f.changed.any() && hit.source!=Source::Mortars)for(auto scanRow:Rows)
    {
        row=scanRow;
        if(row==Hall)continue;
        State after=old;
        after.lost|=f.changed;
        const auto initial=f.detaches;
        for(int n=-RadiusInBays;n<=RadiusInBays;++n)
        {
            if(!after.Gone(n,Lower,row)||after.Gone(n,Deck,row))continue;
            const auto bearing=[&](int k){
                return InBlock(k)&&!after.Gone(k,Lower,row)&&!after.Gone(k,Deck,row);
            };
            const bool left=bearing(n-1),right=bearing(n+1);
            if(left && right)continue;
            const int gap=left?n+1:n-1;
            const double strength=integrity(n);
            if(left!=right && strength>.54 && !after.Gone(n,Room,row) && !after.Gone(n,Roof,row) &&
                (!InBlock(gap)||after.Gone(gap,Deck,row)||strength>integrity(gap)))continue;
            // Wait until the support has actually gone. Dust and a crack
            // signal the second failure, even when it is beside the blast.
            int trigger=0;
            for(int k=n-1;k<=n+1;++k)if(InBlock(k))
                for(auto tier:{Lower,Deck,Room,Roof})trigger=std::max(trigger,initial[Id(k,tier,row)]);
            const int delay=42+int(36.*strength);
            room(n,trigger+delay,true,false);
        }
    }
    // A corridor is carried by the rooms on either side. Once both are
    // gone, there is no free-standing strip of roof, lights or floor.
    // Do this after the lintel checks, including secondary collapses.
    if(f.changed.any())
    {
        row=Hall;
        const auto gone=old.lost|f.changed;
        for(int n=-RadiusInBays;n<=RadiusInBays;++n)
        {
            const auto unsupported=[&](Tier level){
                return gone[Id(n,level,Street)] && gone[Id(n,level,Rear)];
            };
            const auto release=[&](Tier level){
                return 13+std::max(f.detaches[Id(n,level,Street)],f.detaches[Id(n,level,Rear)]);
            };
            if(unsupported(Roof))lose(n,Roof,release(Roof));
            if(unsupported(Room))room(n,release(Room),false,false);
            if(unsupported(Deck))room(n,release(Deck),true,true);
            else if(unsupported(Lower) && gone[Id(n,Deck,Hall)])lose(n,Lower,release(Lower));
        }
    }
    if(f.changed.any() || hit.source==Source::Pass || IsBarrage(hit.source))
    {
        ++f.end.count;
        f.end.lost|=f.changed;
        // Group adjacent failures into short physical beats. This caps the
        // number of distinct collision meshes without merging separate bombs.
        for(int& tick:f.detaches)
        {
            if(dive)tick=((tick+3)/7)*7;
            f.last=std::max(f.last,tick);
        }
    }
    return f;
}

std::array<Vec,Drops> Pattern(State state,Vec mark)
{
    Random aim{(state.seed*0x8a746917u+state.count*0x7541686bu)^0x354b3789u};
    aim.Unit();aim.Unit();
    // One approach vector and one common error per aircraft. A full pass
    // can miss the circle. Individual bombs never home in on the mark.
    const double heading=aim.Unit()*2.*Pi;
    const auto drift=Direction(heading)*std::sqrt(aim.Unit())*8.25;
    const double yaw=aim.Range(-.16,.16);
    const auto spacing=Direction(yaw)*aim.Range(3.2,3.85);
    std::array<Vec,Drops> path;
    for(int i=0;i<Drops;++i)path[i]=mark+drift+spacing*(i-(Drops-1)*.5);
    return path;
}

namespace
{
// The tram's overhead contact wire and current collector are only a
// few centimetres thick. A map mark on the centreline hits the coach.
bool AirSurface(const Play::Arena& map,Vec from,Vec ray,Play::Impact& hit)
{
    const double length=hit.range;
    if(!map.scene.Ray(from,ray,hit))return false;
    const auto local=Tram::Local(from+ray*hit.range);
    if(local.z<=3.793 || local.z>7. || ray.z>=0. || std::abs(local.x)>Tram::Half+.34 ||
        std::abs(local.y)>Tram::Width+.38)return true;
    const double skip=(from.z-3.792)/-ray.z;
    if(skip>=length)return true;
    Play::Impact below{length-skip};
    if(!map.scene.Ray(from+ray*skip,ray,below))return true;
    hit=below;hit.range+=skip;
    return true;
}
Vec Below(const Play::Arena& map,Vec mark)
{
    const Vec high=mark.Flat()+Up*42.;
    Play::Impact surface{48.};
    return AirSurface(map,high,-Up,surface)?high-Up*surface.range:high.Flat();
}

void Scatter(const Play::Arena& map,const Houses& homes,Target& selected)
{
    const auto h=selected.side;
    selected.normal=Up;
    const auto path=Pattern(homes[h],Orient(h,selected.order));
    for(int i=0;i<Drops;++i)
    {
        const Vec strike=Below(map,Orient(h,path[i]));
        if(i)selected.tail[i-1]=strike;
        else selected.point=strike;
    }
}

// Uniform over area. Reject samples outside the battlefield or too close
// to protected starts. Clipping coordinates would concentrate fire along
// the edge. Nothing steers a round toward a player or guarantees a hit.
bool Barrage(const Play::Arena& map,const State& home,Target& mark)
{
    Random spread{(home.seed*0x7fab396bu+home.count*0x151fe33du)^0x149f3801u};
    const bool heavy=mark.source==Source::Artillery;
    if(heavy)spread=Random{(home.seed*0xa51d2badu+home.count*0x1c8afe4du)^0x47f710efu};
    spread.Unit();spread.Unit();
    const auto& bounds=map.Info();
    int placed=0;
    for(int tries=0;tries<1024 && placed<mark.Count();++tries)
    {
        const double angle=spread.Unit()*2.*Pi;
        const auto site=mark.order.Flat()+Direction(angle)*(std::sqrt(spread.Unit())*ScatterRadius(mark.source));
        if(site.x<bounds.west || site.x>bounds.east || std::abs(site.y)>bounds.depth)continue;
        if((site-bounds.Home(0)).FlatSq()<Square(8.9) || (site-bounds.Home(1)).FlatSq()<Square(8.9))continue;
        // A battery lands a loose group inside the wider uncertainty
        // circle. Limit its span without favouring either street frontage.
        // The group cannot straddle the two opposing buildings.
        if(heavy)
        {
            bool grouped=true;
            for(int i=0;i<placed;++i)grouped&=(site-mark.At(i)).FlatSq()<=Square(BatterySpread);
            if(!grouped)continue;
        }
        const auto impact=Below(map,site);
        if(heavy && OnBuilding(SideOf(impact),impact))mark.side=SideOf(impact);
        if(!placed)mark.point=impact;
        else mark.tail[placed-1]=impact;
        ++placed;
    }
    return placed==mark.Count();
}

void Descend(const Play::Arena& map,Target& selected,Vec goal,Vec direction,double reach)
{
    // The aircraft follows the same approach as its bomb. A roof, vehicle
    // or other obstacle along the dive can intercept the requested strike.
    const auto release=goal-direction*14.;
    Play::Impact roof{reach};
    if(AirSurface(map,release,direction,roof))
    {
        selected.point=release+direction*roof.range;
        selected.normal=roof.normal;
        selected.support=roof.support;
    }
    selected.side=SideOf(selected.point);
    selected.dive=direction;
}
}

bool Plot(const Play::Arena& map,const Houses& homes,Source kind,Vec spot,Target& hit)
{
    const auto& bounds=map.Info();
    if((kind!=Source::Dive && kind!=Source::Pass && !IsBarrage(kind)) ||
        !(spot.x>=bounds.west && spot.x<=bounds.east && std::abs(spot.y)<=bounds.depth))return false;
    // Retain the exact click, even in a courtyard or the middle of the
    // building. Never snap a map mark to the street or a room centre.
    const auto h=SideOf(spot);
    const auto order=Below(map,spot);
    Target selected{kind,order,Up,order,h};
    if(IsBarrage(kind))
    {
        if(!Barrage(map,homes[h],selected))return false;
    }
    else if(kind==Source::Pass)Scatter(map,homes,selected);
    else
    {
        const auto local=Orient(h,spot);
        const auto direction=Orient(h,Unit({-.16,-.39*Outward(RowAt(local.y)),-1.}));
        Descend(map,selected,order,direction,14.15);
    }
    hit=selected;
    return true;
}

bool Select(const Play::Arena& map,const Houses& homes,Source type,Vec eye,Vec aim,Target& mark)
{
    if(IsBarrage(type))return false; // map only
    const bool charge=type==Source::Charge;
    Play::Impact face{charge?ChargeReach:118.};
    if(aim.Sq()<1.e-9)return false;
    aim=Unit(aim);
    if(!map.scene.Ray(eye,aim,face) || face.range<.078)return false;
    const Vec p=eye+aim*face.range;
    if(p.z< -3. || p.z>36.)return false;
    const House h=SideOf(p);
    const auto local=Orient(h,p);
    const bool house=OnBuilding(h,p);
    const auto row=RowAt(local.y);
    const double outward=Outward(row);
    // Aim at the side under the crosshair. A roof mark is inset just
    // enough to strike the selected room, including at either gable.
    const double x=Clamp(local.x,-18.24,18.24);
    const Vec order=house?Vec{x,Center(row)-(row==Hall?0.:outward*1.08),6.62}:local;
    Target selected{type,p,face.normal,charge?p:Orient(h,order),h};
    if(charge)selected.support=face.support;
    if(type==Source::Pass)Scatter(map,homes,selected);
    else if(type==Source::Dive)
    {
        const Vec direction=house?Orient(h,Unit({-.16,-.39*outward,-1.})):
            Unit((aim.FlatSq()<1.e-6?North:Unit(aim.Flat()))*.41-Up);
        // An exposed joist or stair is a real target in the ruins. Do
        // not redirect the dive to a roof which is no longer there.
        const bool structural=face.support>=0 || (house && homes[h].Gone(Nearest(local.x),Roof,row));
        const Vec goal=house && !structural?Orient(h,{x,Center(row)-(row==Hall?0.:outward*.60),6.62}):p;
        if(structural){selected.order=p;selected.support=face.support;}
        Descend(map,selected,goal,direction,house && !structural?23.:14.15);
    }
    mark=selected;
    return true;
}
}
