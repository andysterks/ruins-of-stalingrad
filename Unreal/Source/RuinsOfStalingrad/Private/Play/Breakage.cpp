#include "Play/Breakage.h"

namespace Volga::Breakage
{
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
    const int first=source==Source::Pair ? Interval+27:27;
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
    if(!OnFront(feet))return false;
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
    f.source=hit.source;
    f.hit=hit.point;
    f.second=hit.second;
    f.end=old;
    if(f.source!=Source::Pair && !OnFront(hit.point))return f;
    const int center=Nearest(hit.point.x);
    const double offset=hit.point.x/Width-center;
    const bool dive=f.source==Source::Dive;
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
    if(hit.source==Source::Pair)
    {
        // A light pass hits only the two bays under the aircraft. Even a
        // weak span cannot start a chain reaction or erase a ground entrance.
        for(int i=0;i<2;++i)
        {
            const Vec site=i?f.second:f.hit;
            if(!OnFront(site))continue;
            const int n=Nearest(site.x);
            const int tick=i*Interval;
            lose(n,Roof,tick);
            if(Integrity(old.seed,n)<.41 || old.Gone(n,Roof))room(n,tick+4,false,false);
            else lose(n,Balcony,tick+6);
        }
    }
    else if(dive)
    {
        const bool cracked=old.Gone(center,Roof)||old.Gone(center,Lower);
        lose(center,Roof,0);
        room(center,2,cracked||support<.81,cracked||support<.48);
        for(int side:{-1,1})
        {
            double energy=1.09+.48*side*offset-.62*support;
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
        if(hit.point.z<2.65 && !old.Gone(center,Lower))
        {
            lose(center,Lower,0);
            if(support<.16)lose(center,Balcony,17);
            if(support<.065 || old.Gone(center,Roof))room(center,58,true,false);
        }
        else if(hit.point.y>-12.05 && HasPorch(center) && !old.Gone(center,Balcony))
            lose(center,Balcony,0);
        else if(hit.point.z>6.33 && !old.Gone(center,Roof))lose(center,Roof,0);
        else
        {
            const bool deck=hit.point.z<3.55 || old.Gone(center,Lower) || support<.35;
            room(center,0,deck,false);
        }
    }
    if(f.changed || f.source==Source::Pair)
    {
        ++f.end.count;
        f.end.lost|=f.changed;
        // Group adjacent failures into short physical beats. This caps the
        // number of distinct collision meshes without merging separate bombs.
        for(int& tick:f.detaches)
        {
            if(dive)tick=((tick+3)/7)*7;
            else if(f.source==Source::Pair)tick=tick<Interval?0:Interval;
            f.last=std::max(f.last,tick);
        }
    }
    return f;
}

std::array<Vec,2> Pattern(State state,Vec mark)
{
    Random aim{(state.seed*0x8a746917u+state.count*0x7541686bu)^0x354b3789u};
    aim.Unit();aim.Unit();
    const auto drift=Direction(aim.Unit()*2.*Pi)*std::sqrt(aim.Unit())*7.54;
    const auto run=Direction(aim.Range(-.16,.16))*aim.Range(3.36,4.13);
    return {mark+drift-run,mark+drift+run};
}

bool Select(const Play::Arena& map,const State& house,Source type,Vec eye,Vec aim,Target& mark)
{
    Play::Impact face{type==Source::Charge?2.4:84.};
    aim=Unit(aim);
    if(!map.scene.Ray(eye,aim,face))return false;
    Vec p=eye+aim*face.range;
    if(!OnFront(p))return false;
    const Vec order{p.x,-13.52,6.62};
    Vec second;
    if(type==Source::Pair)
    {
        face.normal=Up;
        const auto path=Pattern(house,order);
        for(int i=0;i<2;++i)
        {
            Vec start=path[i];start.z=20.;
            Play::Impact surface{21.};
            if(!map.scene.Ray(start,-Up,surface))return false;
            const Vec strike=start-Up*surface.range;
            if(i)second=strike;
            else p=strike;
        }
    }
    else if(type==Source::Dive)
    {
        // Acquire the selected column from the street. Cast back down to the
        // first surviving surface so a repeat strike can reach a lower storey.
        const Vec direction=Unit({-.16,-.39,-1.});
        p={p.x,-13.04,6.62};
        const Vec release=p-direction*14.;
        Play::Impact roof{20.8};
        if(!map.scene.Ray(release,direction,roof))return false;
        p=release+direction*roof.range;
        face.normal=roof.normal;
    }
    else if(std::abs(face.normal.z)>.55 || std::abs(face.normal.y)<.48 ||
        p.y<-12.96 || p.y>-11.82 || p.z<.29)return false;
    Target selected{type,p,face.normal,second,order};
    if(type==Source::Pair){mark=selected;return true;}
    if(!OnFront(p)||!Resolve(house,selected).changed)return false;
    mark=selected;
    return true;
}
}
