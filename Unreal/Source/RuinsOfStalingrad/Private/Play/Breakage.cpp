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
        if((changed&Bit(i)) && tick>=detaches[i])result|=Bit(i);
    return result;
}
std::vector<StepChange> Failure::Timeline() const
{
    // The first shower lands after half a second. A delayed secondary
    // collapse gets its own pile, with no cover under an intact facade.
    std::vector<StepChange> frames;
    if(!changed)return frames;
    State walls=end;
    walls.lost&=~changed;
    auto ground=walls;
    const int first=(strike.Count()-1)*Interval+27;
    const int final=last>=first?last+27:first;
    for(int tick=0;tick<=final;++tick)
    {
        auto before=walls.lost;
        auto piles=ground.lost;
        walls.lost|=At(tick);
        if(tick==first || tick==final)ground=walls;
        if(before!=walls.lost || piles!=ground.lost)
            frames.push_back({tick,walls,ground});
    }
    return frames;
}
bool Failure::Crushes(Vec feet,int tick) const
{
    if(!OnFront(strike.side,feet))return false;
    feet=Orient(strike.side,feet);
    const int n=Nearest(feet.x);
    const auto released=[&](Tier part,int delay)
    {
        return New(n,part) && tick==detaches[Id(n,part)]+delay;
    };
    if(feet.y>-12.12)return released(Balcony,feet.z>2.4?4:28);
    if(feet.z>2.42)return released(Roof,24) || released(Deck,5);
    return released(Deck,24) || (feet.y>-12.93 && released(Lower,5));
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
Failure Resolve(State old,Target hit)
{
    Failure f;
    f.strike=hit;
    f.end=old;
    if(hit.source!=Source::Pass && !OnFront(hit.side,hit.point))return f;
    const Vec point=Orient(hit.side,hit.point);
    const int center=Nearest(point.x);
    const double offset=point.x/Width-center;
    const bool dive=hit.source==Source::Dive;
    auto lose=[&](int n,Tier l,int tick){
        if(!InBlock(n)||old.Gone(n,l)||(l==Balcony&&!HasPorch(n)))return;
        const int id=Id(n,l);
        auto& time=f.detaches[id];
        time=(f.changed&Bit(id))?std::min(tick,time):tick;
        f.changed|=Bit(id);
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
    const double support=Integrity(old.seed,center);
    if(hit.source==Source::Pass)
    {
        // Small bombs can strip a roof or an upper room. No progressive
        // failure across bays and no loss of the ground-floor approaches.
        for(int i=0;i<hit.Count();++i)
        {
            const Vec site=hit.At(i);
            if(!OnFront(hit.side,site))continue;
            const int n=Nearest(Orient(hit.side,site).x);
            const int tick=i*Interval;
            lose(n,Roof,tick);
            lose(n,Balcony,tick);
            if(Integrity(old.seed,n)<.24 || old.Gone(n,Roof))lose(n,Room,tick);
        }
    }
    else if(dive)
    {
        const bool cracked=old.Gone(center,Roof)||old.Gone(center,Lower);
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
                const double strength=Integrity(old.seed,n);
                const double strain=energy-.64*strength+(old.Gone(n,Lower)?.27:0.);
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
    else
    {
        if(point.z<2.65 && !old.Gone(center,Lower))
        {
            lose(center,Lower,0);
            if(support<.16)lose(center,Balcony,17);
            if(support<.065 || old.Gone(center,Roof))room(center,58,true,false);
        }
        else if(point.y>-12.05 && HasPorch(center) && !old.Gone(center,Balcony))
            lose(center,Balcony,0);
        else if(point.z>6.33 && !old.Gone(center,Roof))lose(center,Roof,0);
        else
        {
            const bool deck=point.z<3.55 || old.Gone(center,Lower) || support<.35;
            room(center,0,deck,false);
        }
    }
    // Re-check supports against the damage from *all* orders. One intact
    // lintel may bridge a single opening. Adjacent openings lose at least
    // their weaker span, and a floor with no bearing on either side falls.
    // Evaluate from a snapshot so left-to-right iteration cannot bias it.
    if(f.changed)
    {
        State after=old;
        after.lost|=f.changed;
        const auto initial=f.detaches;
        for(int n=-RadiusInBays;n<=RadiusInBays;++n)
        {
            if(!after.Gone(n,Lower)||after.Gone(n,Deck))continue;
            const auto bearing=[&](int k){
                return InBlock(k)&&!after.Gone(k,Lower)&&!after.Gone(k,Deck);
            };
            const bool left=bearing(n-1),right=bearing(n+1);
            if(left && right)continue;
            const int gap=left?n+1:n-1;
            const double strength=Integrity(old.seed,n);
            if(left!=right && strength>.54 && !after.Gone(n,Room) && !after.Gone(n,Roof) &&
                (!InBlock(gap)||after.Gone(gap,Deck)||strength>Integrity(old.seed,gap)))continue;
            // Wait until the support has actually gone. Dust and a crack
            // signal the second failure, even when it is beside the blast.
            int trigger=0;
            for(int k=n-1;k<=n+1;++k)if(InBlock(k))
                for(auto tier:{Lower,Deck,Room,Roof})trigger=std::max(trigger,initial[Id(k,tier)]);
            const int delay=42+int(36.*strength);
            room(n,trigger+delay,true,false);
        }
    }
    if(f.changed || hit.source==Source::Pass)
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

bool Select(const Play::Arena& map,const Houses& homes,Source type,Vec eye,Vec aim,Target& mark)
{
    Play::Impact face{type==Source::Charge?ChargeReach:84.};
    aim=Unit(aim);
    if(!map.scene.Ray(eye,aim,face))return false;
    Vec p=eye+aim*face.range;
    const House h=SideOf(p);
    if(!OnFront(h,p))return false;
    const auto& house=homes[h];
    const auto local=Orient(h,p);
    const Vec order{local.x,-13.52,6.62};
    Target selected{type,p,face.normal,Orient(h,order),h};
    if(type==Source::Pass)
    {
        selected.normal=Up;
        const auto path=Pattern(house,order);
        for(int i=0;i<Drops;++i)
        {
            Vec start=Orient(h,path[i]);start.z=20.;
            Play::Impact surface{21.};
            if(!map.scene.Ray(start,-Up,surface))return false;
            const Vec strike=start-Up*surface.range;
            if(i)selected.tail[i-1]=strike;
            else selected.point=strike;
        }
        mark=selected;
        return true;
    }
    if(type==Source::Dive)
    {
        // Acquire the selected column from the street. Cast back down to the
        // first surviving surface so a repeat strike can reach a lower storey.
        const Vec direction=Orient(h,Unit({-.16,-.39,-1.}));
        p=Orient(h,{local.x,-13.04,6.62});
        const Vec release=p-direction*14.;
        Play::Impact roof{20.8};
        if(!map.scene.Ray(release,direction,roof))return false;
        selected.point=release+direction*roof.range;
        selected.normal=roof.normal;
    }
    else if(std::abs(face.normal.z)>.55 || std::abs(face.normal.y)<.48 ||
        local.y<-12.96 || local.y>-11.82 || local.z<.29)return false;
    if(!OnFront(h,selected.point)||!Resolve(house,selected).changed)return false;
    mark=selected;
    return true;
}
}
