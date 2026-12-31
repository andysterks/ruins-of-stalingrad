#include "Combat/Effects.h"
#include "Art/Works.h"
#include "RuinsMode.h"
#include "Components/PointLightComponent.h"

namespace Arsenal
{
using namespace Volga;
using E=EDebris;
namespace
{
void Disk(Mesh& g,Vec at,double size,Color colour,Random& rng)
{
    constexpr int n=11;
    Vec p[n];
    for(int i=0;i<n;++i)
        p[i]=at+Direction(i*2.*Pi/n)*(size*rng.Range(.64,1.28));
    for(int i=0;i<n;++i) g.Tri(at,p[i],p[(i+1)%n],colour);
}
Mesh Shape(E type)
{
    Mesh g;
    Random r{28174};
    switch(type)
    {
    case E::Spray:
        g.Ellipsoid({}, {1.,.72,.73},0x9f1914,6,3);
        g.Ellipsoid({-.41,.24,.12},{.78,.52,.74},0x74100f,5,3);break;
    case E::Blood:
        Disk(g,{},.51,0x69120e,r);
        for(int j=0;j<18;++j)
        {
            const auto p=Direction(j*2.4)*r.Range(.3,1.15);
            Disk(g,p+Up*(.001*j),r.Range(.029,.19),Tint(0x731211,r.Range(.62,1.1)),r);
        }
        break;
    case E::Chip:
        g.Stone({}, {1.1,.78,1.08},0x786154,r,5);break;
    case E::Spark:
        g.Ellipsoid({}, {1.,.61,.61},0xffa23b,5,3);break;
    case E::Pit:
        Disk(g,{},1.,0x80766b,r);
        Disk(g,Up*.023,.68,0x2f2b27,r);
        Disk(g,Up*.042,.34,0x141412,r);break;
    case E::Ash:
        Disk(g,{},1.,0x3a3027,r);
        for(int j=0;j<16;++j) Disk(g,Direction(j*2.4)*r.Range(.25,1.16)+Up*(.001*j),
            r.Range(.11,.52),Tint(0x2e2421,r.Range(.68,1.38)),r);
        break;
    case E::Smoke:
    case E::Haze:
    case E::Fire:
        for(int i=0;i<7;++i)
        {
            const Vec p=Direction(4.12*i,r.Range(-1.2,1.2))*r.Range(.15,.59);
            const Color c=type==E::Fire?(i<3?0xffae31:0xd65812):type==E::Smoke?0x51433a:0xbbab98;
            g.Ellipsoid(p,Vec{.91,.81,.81}*r.Range(.45,1.05),Tint(c,r.Range(.78,1.14)),6,4,r.Range(-1.,1.));
        }
        break;
    case E::Flash:
        g.Tube({0.,0.,0.},{.93,0.,0.},.178,0xffcf75,7,.002);
        for(int i=0;i<6;++i)
        {
            const auto p=Direction(2.*i);
            g.Tube({.06,0.,0.},{r.Range(.37,1.16),p.x*.27,p.y*.27},.089,0xff8e23,5,.002);
        }
        break;
    case E::Casing:
        g.Tube({-.026,0.,0.},{.016,0.,0.},.006,0xc18d50,7);
        g.Tube({.016,0.,0.},{.026,0.,0.},.006,0xb0793d,7,.004);
        g.Tube({-.026,0.,0.},{-.023,0.,0.},.007,0xd3ae62,7);break;
    default:break;
    }
    return g;
}
}
void FEffects::Init(AWorksSite& site)
{
    Terrain=&site;
    // Fixed pools recycle the oldest mark even during a long test session.
    constexpr int sizes[]={180,288,90,70,72,8,30,18,26,2,14};
    static_assert(UE_ARRAY_COUNT(sizes)==int(E::Count));
    for(int i=0;i<int(E::Count);++i)
    {
        const auto type=E(i);
        const bool glow=type==E::Spark || type==E::Flash || type==E::Fire;
        const bool smoke=type==E::Smoke || type==E::Haze;
        auto& batch=Batches[i];
        batch.Pool.SetNum(sizes[i]);
        batch.Stream.Init(site,Shape(type),glow?site.Hot:smoke?site.Soot:site.Paint,sizes[i]);
    }
    Flare=NewObject<UPointLightComponent>(&site);
    Flare->SetMobility(EComponentMobility::Movable);
    Flare->SetCastShadows(false);
    Flare->SetIntensityUnits(ELightUnits::Candelas);
    Flare->SetIntensity(0.f);
    Flare->SetLightColor(FLinearColor(1.f,.55f,.183f));
    Flare->SetSourceRadius(14.f);
    Flare->RegisterComponent();
}
void FEffects::Reset()
{
    for(auto& b:Batches)
    {
        for(int i=0;i<b.Pool.Num();++i)
        {
            b.Pool[i].Active=false;
            b.Stream.Hide(i);
        }
        b.Cursor=b.Spawned=0;
        b.Stream.Flush();
    }
    LightTime=0.;
    Flare->SetIntensity(0.f);
}
FVector FEffects::Ball()
{
    const double a=Rng.Range(-Pi,Pi),z=Rng.Range(-1.,1.);
    const double r=std::sqrt(1.-z*z);
    return {std::cos(a)*r,std::sin(a)*r,z};
}
FFragment& FEffects::Emit(E type,FVector p,FVector v,FVector size,double duration)
{
    auto& batch=Batches[int(type)];
    auto& f=batch.Pool[batch.Cursor];
    batch.Cursor=(batch.Cursor+1)%batch.Pool.Num();
    ++batch.Spawned;
    f=FFragment();
    f.Active=true;f.Duration=duration;
    f.Position=p;f.Velocity=v;f.Size=size;
    f.Spin=Rng.Range(-Pi,Pi);
    return f;
}
void FEffects::Stamp(E type,FVector p,FVector n,double size)
{
    const double raise=type==E::Ash?.008:.0022;
    // A centre point alone can leave a large mark hanging in the air.
    // Limit each splat to the extent of the surface underneath it.
    if(size>.035)
    {
        FVector a,b;
        n.FindBestAxisVectors(a,b);
        for(int attempt=0;attempt<4;++attempt)
        {
            bool fits=true;
            for(auto v:{a,-a,b,-b})
            {
                FContact edge{.044};
                if(!Terrain->ShotSurface->Trace(p+v*size+n*.022,-n,edge) || FMath::Abs(edge.Distance-.022)>.013)
                    {fits=false;break;}
            }
            if(fits) break;
            size*=.6;
        }
    }
    auto& f=Emit(type,p+n*(raise+Rng.Range(0.,.001)),{},FVector(size,size*Rng.Range(.66,1.08),size),0.);
    f.Axis=FQuat(n,f.Spin)*FQuat::FindBetweenNormals(FVector::UpVector,n);
}
void FEffects::ClearUniform(int index)
{
    auto& batch=Batches[int(E::Blood)];
    for(int i=0;i<batch.Pool.Num();++i)
    {
        auto& f=batch.Pool[i];
        if(f.Active && f.Owner==index){f.Active=false;batch.Stream.Hide(i);}
    }
}
void FEffects::Spatter(const FSoldier& target,int32 index,int32 part,FVector p,FVector dir,FVector normal,double intensity)
{
    // This runs on every flesh contact, before damage / death branching.
    // The small contact stain moves with the struck bone.
    if(part>=0)
    {
        const auto& pose=target.Pose[part];
        auto& f=Emit(E::Blood,pose.InverseTransformPosition(p+normal*.0027),{},FVector(.064*intensity),0.);
        f.Axis=pose.GetRotation().Inverse()*FQuat(normal,f.Spin)*FQuat::FindBetweenNormals(FVector::UpVector,normal);
        f.Owner=index;f.Part=part;
    }
    const int n=int(18.*intensity)+4;
    for(int j=0;j<n;++j)
    {
        const double size=Rng.Range(.008,.022)*std::sqrt(intensity);
        FVector v=(dir*(j%3==0?-.51:1.)+Ball()*Rng.Range(.55,1.52))*Rng.Range(1.52,4.31);
        v.Z+=.65;
        Emit(E::Spray,p+normal*.012,v,{size*2.4,size,size},Rng.Range(.42,.96));
    }
    for(int j=0;j<8;++j)
    {
        FVector ray=(dir+Ball()*.39-FVector::UpVector*(j>4?1.9:.05)).GetSafeNormal();
        FContact hit{Rng.Range(.65,2.21)};
        if(Terrain->ShotSurface->Trace(p,ray,hit))
            Stamp(E::Blood,p+ray*hit.Distance,hit.Normal,Rng.Range(.02,.113)*intensity);
    }
}
void FEffects::SurfaceStrike(FVector p,FVector n,bool metal)
{
    Stamp(E::Pit,p,n,metal?.021:.034);
    for(int i=0;i<12;++i)
    {
        auto dir=Ball();
        if((dir|n)<0.) dir=-dir;
        const bool spark=metal && i<10;
        Emit(spark?E::Spark:E::Chip,p+n*.018,(dir+n*.36)*Rng.Range(.94,spark?9.11:4.78),
             spark?FVector(.066,.005,.005):FVector(Rng.Range(.005,.023)),spark?.25:.59);
    }
    for(int j=0;j<(metal?2:5);++j)
        Emit(E::Haze,p+n*.035,(n+Ball()*.7)*Rng.Range(.21,.91),FVector(Rng.Range(.088,.17)),Rng.Range(.33,.67));
}
void FEffects::Pulse(FVector at,float intensity,float radius,double time)
{
    if(LightTime>0. && Brightness>intensity) return;
    LightTime=LightDuration=time;Brightness=intensity;
    Flare->SetWorldLocation(at*100.);
    Flare->SetAttenuationRadius(radius*100.f);
    Flare->SetIntensity(intensity);
}
void FEffects::Muzzle(FVector p,FVector d)
{
    Pulse(p,56.f,3.2f,.072);
    auto& f=Emit(E::Flash,p,{},FVector(.273),.044);
    f.Axis=d.ToOrientationQuat();
    for(int j=0;j<2;++j)
        Emit(E::Haze,p+d*.087,d*Rng.Range(.51,1.99)+Ball()*.19+FVector(0.,0.,.47),
             FVector(Rng.Range(.025,.051)),.205+j*.054);
}
void FEffects::Eject(FVector p,FVector velocity)
{
    Emit(E::Casing,p,velocity,FVector(1.),2.9);
}
void FEffects::Burst(FVector p)
{
    Pulse(p+FVector(0.,0.,.36),535.f,9.f,.214);
    FContact ground{1.32};
    if(Terrain->ShotSurface->Trace(p,-FVector::UpVector,ground))
        Stamp(E::Ash,p-FVector::UpVector*ground.Distance,ground.Normal,.59);
    for(int i=0;i<14;++i)
    {
        FVector v=Ball();
        v.Z=FMath::Abs(v.Z)*1.46;
        Emit(E::Fire,p+v*.13,v*Rng.Range(1.9,5.7),FVector(Rng.Range(.21,.62)),Rng.Range(.091,.229));
    }
    for(int i=0;i<26;++i)
    {
        auto v=Ball()*Rng.Range(.28,1.8);
        v.Z=FMath::Abs(v.Z)+.21;
        const bool billow=i<16;
        Emit(billow?E::Smoke:E::Haze,p+v*.08,v,FVector(Rng.Range(.37,.89)),Rng.Range(.85,2.54));
    }
    for(int i=0;i<84;++i)
    {
        auto v=Ball()*Rng.Range(1.6,11.4);
        v.Z=FMath::Abs(v.Z)*.84;
        const bool spark=i%3==0;
        Emit(spark?E::Spark:E::Chip,p+v*.014,v,spark?FVector(.109,.009,.009):FVector(Rng.Range(.013,.054)),
             spark?Rng.Range(.085,.43):Rng.Range(.55,1.81));
    }
}

void FEffects::Animate(E type,FEffectBatch& batch,double dt,const FCompany& company)
{
    const bool fog=type==E::Haze || type==E::Smoke || type==E::Fire;
    for(int i=0;i<batch.Pool.Num();++i)
    {
        auto& f=batch.Pool[i];
        if(!f.Active) continue;
        if(f.Duration<=0.)
        {
            if(f.Owner>=0)
            {
                const auto& man=company.Men[f.Owner];
                if(!man.Visible) batch.Stream.Hide(i);
                else
                {
                    const auto& bone=man.Pose[f.Part];
                    batch.Stream.Set(i,FTransform(bone.GetRotation()*f.Axis,bone.TransformPosition(f.Position),f.Size));
                }
            }
            else if(!f.Stamped)
            {
                batch.Stream.Set(i,FTransform(f.Axis,f.Position,f.Size));
                f.Stamped=true;
            }
            continue;
        }
        const double t=f.Age/f.Duration;
        if(t>=1.)
        {
            f.Active=false;
            batch.Stream.Hide(i);
            continue;
        }
        const double step=f.Age==0.?0.:FMath::Min(dt,f.Duration-f.Age);
        f.Age+=dt;
        FVector size=f.Size;
        if(fog)
        {
            const bool hot=type==E::Fire;
            f.Velocity*=FMath::Exp(-step*1.78);
            f.Velocity.Z+=step*(type==E::Smoke?.95:.44);
            f.Position+=f.Velocity*step;
            size*=(.32+.78*Smooth(0.,hot?.27:.32,t))*(1.-Smooth(hot?.44:.33,1.,t));
            f.Axis=FQuat(FVector::UpVector,f.Spin*(1.+.22*t));
        }
        else if(type==E::Flash) size*=1.-t;
        else
        {
            const FVector delta=(f.Velocity-FVector(0,0,4.905*step))*step;
            f.Velocity.Z-=9.81*step;
            const FVector dir=delta.GetSafeNormal();
            FContact hit{delta.Size()};
            if(step>0. && Terrain->ShotSurface->Trace(f.Position,dir,hit))
            {
                f.Position+=dir*hit.Distance;
                if(type==E::Spray)
                    Stamp(E::Blood,f.Position,hit.Normal,f.Size.Y*Rng.Range(.81,2.29));
                if(type==E::Casing || type==E::Chip)
                {
                    f.Position+=hit.Normal*(type==E::Casing?.005:f.Size.Z*.48);
                    f.Velocity=f.Velocity.MirrorByVector(hit.Normal)*.36;
                }
                else {f.Active=false;batch.Stream.Hide(i);continue;}
            }
            else f.Position+=delta;
            if(type==E::Spray || type==E::Spark) f.Axis=f.Velocity.ToOrientationQuat();
            else f.Axis=FRotator(f.Spin*74.*t,f.Spin*386.*t,f.Spin*231.*t).Quaternion();
            size*=1.-Smooth(.6,1.,t);
        }
        batch.Stream.Set(i,FTransform(f.Axis,f.Position,size));
    }
    batch.Stream.Flush();
}
void FEffects::Advance(double dt,const FCompany& company)
{
    if(LightTime>0.)
    {
        Flare->SetIntensity(Brightness*float(Square(LightTime/LightDuration)));
        LightTime=FMath::Max(0.,LightTime-dt);
    }
    else if(Flare->Intensity>0.f) Flare->SetIntensity(0.f);
    for(int i=0;i<int(E::Count);++i) Animate(E(i),Batches[i],dt,company);
}
}
