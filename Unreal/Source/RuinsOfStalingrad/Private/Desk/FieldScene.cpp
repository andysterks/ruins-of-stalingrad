#include "Desk/FieldScene.h"
#include "Art/Loadout.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Arsenal;
void FFieldScene::Init(ARuinsWalker& Walker,int Player)
{
    Slot=Player;
    Owner=&Walker;
    Site=Walker.Site;
    Site->ShowFigures(false);
    if(Walker.Rifle)Walker.Rifle->SetHiddenInGame(true);
    for(int side=0;side<2;++side)
    {
        const auto uniform=TailorUniform(side==1);
        for(int k=0;k<PieceCount;++k)
        {
            if(k==LongGun)continue;
            Soldiers.Kits[side].Mesh[k].Init(*Site,uniform[k],Site->Paint,Players/2,true);
        }
        Held[side].Init(*Site,side?Grenade(true):StickGrenade(true),Site->Paint,Players/2,true);
        Bombs[side].Init(*Site,side?Grenade(false):StickGrenade(false),Site->Paint,Packets,true);
        Station[side].Init(*Site,Gear::Telephone(side),Site->Paint,1,true);
        Smoke[side].Init(*Site,Gear::Cloud(side),Site->Soot,Bursts*3);
    }
    for(int gun=0;gun<Play::Frag;++gun)Guns[gun].Init(*Site,Gear::Body(gun,false),Site->Paint,gun>=Walther?Players/2:1,true);
    Satchel.Init(*Site,Gear::Case(),Site->Paint,1,true);
    Hands.Init(*Site,Slot);
    Fx.Init(*Site);
    Equip();
    Chart();
}
void FFieldScene::Equip()
{
    const TCHAR* NamesList[]={
        TEXT("mosin1"),TEXT("mosin2"),TEXT("mosin3"),TEXT("p38"),TEXT("schmeisser"),TEXT("shpagin"),TEXT("mg34"),TEXT("dp27"),
        TEXT("lob"),TEXT("fragment"),TEXT("iron"),TEXT("strike"),TEXT("brick"),TEXT("knock"),TEXT("fall"),TEXT("feed"),TEXT("cycle"),
        TEXT("mag"),TEXT("ringpin"),TEXT("satchel"),TEXT("handset"),TEXT("signal"),TEXT("incoming"),TEXT("pass"),TEXT("change"),TEXT("point")};
    static_assert(UE_ARRAY_COUNT(NamesList)==int(ECue::Count));
    Owner->RangeAudio.Reset();
    for(const auto* name:NamesList)
    {
        const auto path=FString::Printf(TEXT("/Game/Ruins/S_%s.S_%s"),name,name);
        Owner->RangeAudio.Add(LoadObject<USoundBase>(nullptr,*path));
    }
    Owner->ImpactAudio=NewObject<USoundAttenuation>(Owner);
    auto& audio=Owner->ImpactAudio->Attenuation;
    audio.bAttenuate=true;
    audio.bSpatialize=true;
    audio.AttenuationShapeExtents=FVector(328.,0.,0.);
    audio.FalloffDistance=7800.f;
    audio.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
}
void FFieldScene::Sound(ECue Cue,float Volume,float Pitch,const FVector* Where)
{
    auto* wave=Owner->RangeAudio[int(Cue)].Get();
    if(!wave || Volume<.003f)return;
    if(Where)
    {
        const float d=float((*Where-Eye*.01).Size());
        // Preserve the direction of the shell crack in the rain. It
        // carries farther than footsteps or individual bullet strikes.
        const bool gun=Cue==ECue::Artillery || Cue==ECue::ShellWind;
        float gain=Volume/(1.f+FMath::Max(0.f,d-4.f)*(gun?.032f:.063f));
        if(d>1.75f && !Site->ShotSurface->Clear(Eye*.01,*Where,.294))gain*=gun?.74f:.56f;
        if(gain>.005f)
            UGameplayStatics::PlaySoundAtLocation(Owner,wave,*Where*100.,gain,Pitch,0.f,Owner->ImpactAudio);
    }
    else UGameplayStatics::PlaySound2D(Owner,wave,Volume,Pitch);
}
void FFieldScene::Report(int GunId,const FVector* At)
{
    const bool bolt=GunId==Kar98 || GunId==Mosin;
    const float pitch=float(Random.Range(.951,1.042))*(GunId==Kar98?1.15f:GunId==Tokarev?1.079f:1.f);
    ECue cue=ECue::Pistol;
    if(bolt)cue=ECue(int(ECue::Rifle1)+int(Random.Unit()*3.));
    if(GunId==MP40)cue=ECue::MachinePistol;
    if(GunId==Shpagin)cue=ECue::Drum;
    if(GunId==MG34)cue=ECue::LightMG;
    if(GunId==Degtyaryov)cue=ECue::Pan;
    const float loud=bolt?.923f:GunId==MG34?.762f:GunId>=Walther?.52f:.674f;
    Sound(cue,loud*(At?.88f:1.f),pitch,At);
}
void FFieldScene::Immediate(int gun)
{
    LastBang=Time;
    Report(gun,nullptr);
}
void FFieldScene::Uniform(int index,const Man& p)
{
    DressRig(Soldiers.Men[index],index,p);
}
void DressRig(FSoldier& body,int index,const Man& p)
{
    const auto rig=Play::Pose(p,index);
    const auto up=Unreal(rig.spine-rig.pelvis).GetSafeNormal();
    const auto right=Unreal(rig.right);
    const auto q=FRotationMatrix::MakeFromZY(up,right).ToQuat();
    const auto gun=FRotationMatrix::MakeFromXY(Unreal(rig.barrel-rig.rifle),Unreal(Direction(p.yaw).Right())).ToQuat();
    const auto root=Unreal(rig.pelvis);
    body.Pose[Tunic]=FTransform(q,root);
    const FQuat head=FRotationMatrix::MakeFromZY(Unreal(rig.head-rig.neck),Unreal(Direction(p.yaw).Right())).ToQuat();
    body.Pose[Helmet]=FTransform(head,Unreal(rig.neck));
    body.Pose[LongGun]=FTransform(gun,Unreal(rig.rifle));
    auto& pins=body.Pins;
    using P=FSoldier;
    pins[P::Crown].P=Unreal(rig.head);
    pins[P::Pack].P=root+q.RotateVector({-.22,.0,.295});
    pins[P::Butt].P=Unreal(rig.rifle)+gun.RotateVector({-.231,0.,-.072});
    pins[P::Barrel].P=Unreal(rig.rifle)+gun.RotateVector({1.043,0.,0.});
    body.WalkVelocity=Unreal(p.velocity);
    for(int k=0;k<2;++k)
    {
        const int j=k*P::Stride,n=k*SideCount;
        const auto hip=Unreal(rig.hip[k]),knee=Unreal(rig.knee[k]);
        const auto ankle=Unreal(rig.ankle[k]),toe=Unreal(rig.toe[k]);
        const auto shoulder=Unreal(rig.shoulder[k]),elbow=Unreal(rig.elbow[k]),hand=Unreal(rig.hand[k]);
        pins[P::WaistL+k].P=pins[P::Hip+j].P=hip;
        pins[P::Knee+j].P=knee;pins[P::Ankle+j].P=ankle;pins[P::Toe+j].P=toe;
        pins[P::CollarL+k].P=pins[P::Shoulder+j].P=shoulder;
        pins[P::Elbow+j].P=elbow;pins[P::Wrist+j].P=hand;
        body.Part(Thigh+n,hip,knee,.445);
        body.Part(Shin+n,knee,ankle,.43);
        const auto shoe=FRotationMatrix::MakeFromXZ(toe-ankle,knee-ankle).ToQuat();
        body.Pose[Boot+n]=FTransform(shoe*FRotator(11.,0.,0.).Quaternion(),ankle);
        body.Part(Sleeve+n,shoulder,elbow,.305);
        body.Part(Forearm+n,elbow,hand,.264);
        body.Pose[Hand+n]=FTransform(gun,hand+gun.RotateVector({.019,k?-.008:.008,.004}));
    }
}
void FFieldScene::Move(const Round& state,double dt)
{
    for(int i=0;i<Players;++i)
    {
        const auto& p=state.men[i];
        auto& soldier=Soldiers.Men[i];
        const bool fresh=!Ready[i] || Lives[i]!=p.spawn;
        if(fresh)
        {
            Fx.ClearUniform(i);
            soldier.Spawn({Unreal(p.pos),p.yaw,.218+2.12*i},Team(i)!=0);
            Ready[i]=true;
            Lives[i]=p.spawn;
            Equipment[i]=p.kit;
            Footing[i]=p.stride;
            Toss[i]=Cycle[i]=false;
            Fall[i]=0.;
            if(Slot==i)
            {
                Fallen=Planted=false;
                DropTime=Vertical=0.;
                Floor=p.pos.z;
                News.Downed.Empty();
                News.Red=News.Pressure=0.;
            }
        }
        if(p.Alive()||soldier.Alive())Uniform(i,p);
        if(!p.Alive())continue;
        soldier.Life=p.hp;
        soldier.SinceHit=p.lastHit;
        const auto point=Unreal(p.pos)+FVector(0.,0.,.231);
        const bool controlled=i==Slot;
        const FVector* where=controlled?nullptr:&point;
        if(p.kit!=Equipment[i] && controlled)Sound(ECue::Switch,.318f,p.kit==Bomb?.819f:1.083f);
        Equipment[i]=p.kit;
        if(p.throwing&&!Toss[i])Sound(ECue::Pin,.347f,.992f,where);
        Toss[i]=p.throwing;
        if(p.lastShot<.112)Cycle[i]=false;
        if(p.kit==Primary && Class(i)==Play::Rifle && !Cycle[i] && p.lastShot>=.162 && p.lastShot<.389 && p.load==0.)
        {
            Sound(ECue::Bolt,.46f,i==Kar98?1.037f:.945f,where);
            Cycle[i]=true;
            const auto right=Unreal(Direction(p.yaw).Right());
            Fx.Eject(Unreal(p.Eye())+right*.173,2.26*right+FVector(0.,0.,1.121));
        }
        if(!fresh && p.grounded && p.velocity.FlatSq()>.086 &&
            std::sin(p.stride-.27)*std::sin(Footing[i]-.27)<=0. && FMath::Abs(Wrap(p.stride-Footing[i]))>.0001)
        {
            ++Steps;
            const int n=Shoe[i]++%3;
            const float gain=p.Down()?.057f:p.Low()?.112f:p.running?.29f:.213f;
            const float pitch=float(Random.Range(.923,1.072))*(p.Down()?.834f:1.f);
            const bool indoor=Site->ExposureAt(point*100.)<.3;
            const auto wave=(p.pos.z>2.43 && state.map!=Tenements?Owner->MetalSteps[n]:indoor?Owner->Paving[n]:Owner->FeetSounds[n]).Get();
            if(wave)
            {
                if(controlled)UGameplayStatics::PlaySound2D(Owner,wave,gain,pitch);
                else
                {
                    const double d=(point-Eye*.01).Size();
                    if(d<21.)
                    {
                        const bool clear=Site->ShotSurface->Clear(Eye*.01,point,.225);
                        UGameplayStatics::PlaySoundAtLocation(Owner,wave,point*100.,
                            gain*(clear?1.f:.327f)*float(1.-Smooth(3.,21.,d)),pitch,.0f,Owner->ImpactAudio);
                    }
                }
            }
        }
        Footing[i]=p.stride;
    }
}
void FFieldScene::Update(const Observer& obs,const Events& events,double dt,bool seeHands)
{
    Time+=dt;
    News.Decay(dt);
    const Round& state=obs.display;
    Move(state,dt);
    for(const auto& event:events)Action(event,state);
    Display(state,dt,seeHands);
    Camera(state,dt);
#if WITH_EDITOR
    if(RailFOV>0.f)
    {
        Eye=RailEye;
        Angle=RailAngle;
        FieldOfView=RailFOV;
        seeHands=false;
    }
#endif
    Hands.Present(Slot,state.men[Slot],Time,dt,Eye,Angle,seeHands&&state.men[Slot].Alive()&&state.phase!=Victory);
    World(state,dt);
    Fx.Advance(dt,Soldiers);
}
}
