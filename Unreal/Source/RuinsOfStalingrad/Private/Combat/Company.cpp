#include "Combat/Company.h"
#include "Art/Works.h"
#include "RuinsMode.h"
#include "Engine/World.h"

namespace Arsenal
{
using namespace Volga;

void FCompany::Init(AWorksSite& site,uint32 seed)
{
    for(int uniform=0;uniform<2;++uniform)
    {
        const auto pattern=TailorUniform(uniform!=0);
        for(int i=0;i<PieceCount;++i)
        {
            auto& kit=Kits[uniform];
            kit.Geometry[i].Build(pattern[i]);
            StaticBudget+=kit.Geometry[i].Count();
            kit.Mesh[i].Init(site,pattern[i],site.Paint,PerUniform,true);
        }
    }
    // Replace both immobile scale references with the same interactive rig.
    site.ShowFigures(false);
    Scatter(site,seed,FVector(Stops[0].feet.x,Stops[0].feet.y,.0));
    Reset(true);
}
namespace
{
struct FPatch {double X,Y,Width,Depth,Z,Heading;};
// A bounded search in each room guarantees coverage on all three levels.
// The first pair is repeatable. The other 22 posts choose new ground,
// stance, direction and patrol length on each shuffle.
constexpr FPatch Patches[]={
    {-1.47,-11.635,0.,0.,0.,164.},{-1.47,-10.165,0.,0.,0.,196.},
    {-7.3,-1.91,1.09,.82,0.,174.},{-5.53,1.85,1.28,1.02,0.,-157.},
    {-13.76,-10.4,2.38,3.15,0.,75.},{-15.48,7.,.61,2.91,0.,-55.},
    {-16.07,-27.,2.98,4.28,0.,108.},{-14.66,26.86,3.72,5.4,0.,-85.},
    {-10.09,-15.,.97,2.38,0.,-98.},{-9.56,15.,.82,2.14,0.,135.},
    {.92,-1.71,2.25,1.31,0.,147.},{3.08,1.17,2.05,1.38,0.,-110.},
    {-.32,8.16,1.19,3.91,0.,-76.},{6.64,-6.26,.79,3.4,0.,156.},
    {-3.47,-17.77,2.52,3.37,0.,11.},{-3.29,17.73,2.55,3.27,0.,-76.},
    {8.52,-11.18,.72,4.44,WalkZ,89.},{8.65,-.44,.78,4.17,WalkZ,169.},
    {8.44,11.89,.87,4.24,WalkZ,-89.},
    {CellarX,-4.82,.52,2.94,CellarZ,-87.},{CellarX,4.97,.54,3.35,CellarZ,91.},
    {4.87,-29.53,2.7,2.7,0.,166.},{-2.12,27.57,2.33,2.91,0.,152.},
    {6.44,26.97,2.55,3.88,0.,-150.}
};
static_assert(UE_ARRAY_COUNT(Patches)==Population);
bool FreeAt(const AWorksSite& site,FVector at)
{
    const FVector u=FVector::UpVector;
    FHitResult floor;
    if(!site.GetWorld()->LineTraceSingleByChannel(floor,(at+u*.34)*100.,(at-u*.29)*100.,ECC_WorldStatic)
        || floor.ImpactNormal.Z<.985 || FMath::Abs(floor.ImpactPoint.Z-at.Z*100.)>6.) return false;
    // Do not spawn inside a lathe, shelf, post, or a pile of visible rubble.
    if(site.GetWorld()->OverlapBlockingTestByChannel((at+u*.954)*100.,FQuat::Identity,
        ECC_WorldStatic,FCollisionShape::MakeCapsule(44.f,89.f))) return false;
    for(double h:{.32,.95,1.52})
        for(int i=0;i<8;++i)
        {
            const double t=i*Pi*.25;
            FContact edge{.48};
            if(site.ShotSurface->Trace(at+u*h,{std::cos(t),std::sin(t),0.},edge)) return false;
        }
    return true;
}
}
void FCompany::Scatter(const AWorksSite& site,uint32 seed,FVector avoid)
{
    Seed=seed?seed:27;
    Random r{Seed};
    Fallbacks=0;
    for(int i=0;i<Population;++i)
    {
        const auto& q=Patches[i];
        auto& slot=Layout[i];
        slot={};
        slot.Base=FVector(q.X,q.Y,q.Z+.01);
        slot.Phase=r.Range(.1,6.27);
        slot.Heading=q.Heading*Deg;
        if(i<2) continue;
        const auto valid=[&](FVector v)
        {
            if(FVector::DistSquared(avoid,v)<Square(1.54)) return false;
            for(const auto& stop:Stops)
                if(FVector::DistSquared(v,FVector(stop.feet.x,stop.feet.y,stop.feet.z))<Square(1.97)) return false;
            for(int j=0;j<i;++j) if(FVector::DistSquared(Layout[j].Base,v)<Square(1.89+Layout[j].Patrol)) return false;
            return FreeAt(site,v);
        };
        bool placed=false;
        for(int attempt=0;attempt<50 && !placed;++attempt)
        {
            const FVector v=slot.Base+FVector(q.Width*r.Range(-1.,1.),q.Depth*r.Range(-1.,1.),0.);
            if(valid(v))
            {
                slot.Base=v;
                FContact floor{.34};
                if(site.ShotSurface->Trace(v+FVector(0.,0.,.17),-FVector::UpVector,floor))
                    slot.Base.Z+=.171-floor.Distance;
                placed=true;
            }
        }
        if(!placed) ++Fallbacks;
        slot.Crouch=i>2 && r.Unit()<.27;
        slot.Heading+=r.Range(-1.,1.)*(i==2?.35:i==3?.86:Pi);
        if(i==2 || i==3 || i==18 || i==20 || slot.Crouch || (i%4!=0 && r.Unit()>.26)) continue;
        for(int attempt=0;attempt<8;++attempt)
        {
            const double heading=r.Range(-Pi,Pi);
            const double length=r.Range(.96,1.71);
            const FVector travel(std::cos(heading)*length,std::sin(heading)*length,0.);
            bool good=true;
            for(double t:{-1.,-.667,-.333,.333,.667,1.})
                if(!valid(slot.Base+travel*t)) { good=false;break; }
            if(!good) continue;
            slot.Patrol=length;
            slot.Heading=heading;
            break;
        }
    }
}
void FCompany::Reset(bool showPair)
{
    for(int i=0;i<Population;++i)
    {
        Men[i].Spawn(Layout[i],(i&1)!=0);
        Men[i].Visible=i>=2||showPair;
        Sync(i);
    }
    Flush();
}
void FCompany::ShowPair(bool enable)
{
    for(int i=0;i<2;++i) {Men[i].Visible=enable;Sync(i);}
}
void FCompany::Sync(int32 index)
{
    auto& person=Men[index];
    auto& kit=Kits[int(person.Olive)];
    for(int i=0;i<PieceCount;++i)
    {
        if(person.Visible) kit.Mesh[i].Set(index/2,person.Pose[i]);
        else kit.Mesh[i].Hide(index/2);
    }
}
void FCompany::Flush()
{
    for(auto& kit:Kits) for(auto& item:kit.Mesh) item.Flush();
}
int32 FCompany::Remaining() const
{
    int count=0;
    for(const auto& man:Men) if(man.Visible&&man.Alive()) ++count;
    return count;
}
bool FCompany::Trace(FVector from,FVector dir,FContact& hit) const
{
    bool touched=false;
    for(int index=0;index<Population;++index)
    {
        const auto& man=Men[index];
        if(!man.Visible) continue;
        const auto& kit=Kits[int(man.Olive)];
        const FVector delta=man.Pose[Tunic].GetTranslation()-from;
        const double closest=FMath::Clamp(dir|delta,0.,hit.Distance);
        if(man.Alive() && (delta-dir*closest).SizeSquared()>1.76) continue;
        for(int i=0;i<PieceCount;++i)
        {
            if(i==LongGun) continue;
            const FTransform& bone=man.Pose[i];
            if(!kit.Geometry[i].Trace(bone.InverseTransformPosition(from),bone.InverseTransformVector(dir),hit)) continue;
            hit.Normal=bone.GetRotation().RotateVector(hit.Normal/bone.GetScale3D()).GetSafeNormal();
            hit.Target=index;
            hit.Part=i;
            touched=true;
        }
    }
    return touched;
}

bool FCompany::Expose(const FSurface& site,int index,FVector origin,double& distance,double& power,int32& mask,FVector& spot) const
{
    const auto& man=Men[index];
    if(!man.Visible) return false;
    distance=6.2;
    mask=0;
    double weight=0.;
    // A small exposed limb can be wounded around the corner of a crate.
    // A kill or a dismemberment needs much more than that one clear ray.
    const auto probe=[&](int pin,int bit,double contribution)
    {
        const FVector p=man.Pins[pin].P;
        const double d=(p-origin).Size();
        if(d>6.2 || !site.Clear(origin,p)) return;
        weight+=contribution;
        mask|=1<<bit;
        if(d<=distance) {distance=d;spot=p;}
    };
    for(int h=0;h<2;++h)
    {
        probe(FSoldier::Elbow+h*FSoldier::Stride,h*2,.07);
        probe(FSoldier::Knee+h*FSoldier::Stride,h*2+1,.08);
        probe(FSoldier::WaistL+h,4,.14);
        probe(FSoldier::CollarL+h,4,.14);
    }
    probe(FSoldier::Crown,4,.14);
    power=Clamp((6.2-distance)/4.36)*Clamp(weight*1.31);
    return power>.004;
}
}
