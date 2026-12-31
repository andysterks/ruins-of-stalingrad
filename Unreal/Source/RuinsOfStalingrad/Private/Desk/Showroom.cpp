#include "Desk/DispatchGame.h"
#include "Art/Loadout.h"
#include "Components/PointLightComponent.h"
#include "UObject/ObjectKey.h"
#include "Components/AudioComponent.h"
#include "ProceduralMeshComponent.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;

struct FShowroom
{
    Arsenal::FSoldier Hero;
    FObjectKey Identity;
    int View=-1,Selected=-1;
    UPointLightComponent *Key=nullptr,*Rim=nullptr;
    UProceduralMeshComponent* Pattern[2][PieceCount]{};
    UProceduralMeshComponent* Items[Players]{};
    explicit FShowroom(AWorksSite& area):Identity(&area)
    {
        View=area.DistrictId;
        area.ShowFigures(false);
        const auto part=[&](const Mesh& mesh)
        {
            auto* c=area.MakePiece(area,mesh);
            c->SetOnlyOwnerSee(false);c->SetCastShadow(false);
            return c;
        };
        for(int i=0;i<2;++i)
        {
            auto uniform=TailorUniform(i!=0);
            for(int k=0;k<PieceCount;++k)
                if(k!=LongGun)Pattern[i][k]=part(uniform[k]);
        }
        for(int i=0;i<Players;++i)Items[i]=part(Gear::Body(i,false));
        const auto lamp=[&](FLinearColor c,float power)
        {
            auto* l=NewObject<UPointLightComponent>(&area);
            l->SetMobility(EComponentMobility::Movable);
            l->SetCastShadows(false);l->SetLightColor(c);
            l->SetIntensityUnits(ELightUnits::Candelas);
            l->SetIntensity(power);l->SetAttenuationRadius(126.f);
            l->RegisterComponent();
            return l;
        };
        Key=lamp(FLinearColor(1.f,.802f,.604f),2.36f);
        Rim=lamp(FLinearColor(.632f,.831f,1.f),5.2f);
    }
    void Dismiss()
    {
        for(auto& unit:Pattern)for(auto* piece:unit)if(piece)piece->SetHiddenInGame(true);
        for(auto* prop:Items)prop->SetHiddenInGame(true);
        Key->SetVisibility(false);
        Rim->SetVisibility(false);
    }
    void Frame(int id,double time,FVector eye,FRotator angle)
    {
        if(Selected!=id)
        {
            for(int k=0;k<PieceCount;++k) if(k!=LongGun)
                for(int i=0;i<2;++i) Pattern[i][k]->SetHiddenInGame(i!=Team(id));
            for(int i=0;i<Players;++i)Items[i]->SetHiddenInGame(i!=id);
            Selected=id;
        }
        // An in-world portrait. Every joint and held item uses the same
        // silhouettes as the match. No second camera or scene capture.
        const double swell=std::sin(time*2.014);
        Man pose;
        pose.yaw=4.057+.024*std::sin(time*.648);
        pose.pitch=.012*swell-.127;
        pose.pos={1.79,.794,-1.421+.0049*swell};
        pose.stride=time;
        DressRig(Hero,id,pose);
        const FQuat turn=FRotator(4.5+1.27*std::cos(time*.841),-6.6+5.9*std::sin(time*.41),.89).Quaternion();
        Hero.Pose[Helmet].SetRotation(Hero.Pose[Helmet].GetRotation()*turn);
        constexpr double scale=.391;
        const FTransform camera(angle,eye,FVector(scale));
        for(int k=0;k<PieceCount;++k)
        {
            auto body=Hero.Pose[k];
            body.ScaleTranslation(100.);
            auto* c=k==LongGun?Items[id]:Pattern[Team(id)][k];
            c->SetWorldTransform(body*camera);
        }
        Key->SetWorldLocation(camera.TransformPosition({56.,5.,56.}));
        Rim->SetWorldLocation(camera.TransformPosition({209.,87.,52.}));
    }
};
void FGame::Deploy()
{
    const bool same=Hall && Hall->Identity==FObjectKey(Owner.Site.Get()) && Owner.Site->DistrictId==Map;
    if(same)Hall->Dismiss();
    Hall.Reset();
    if(Online && HoldMode)Owner.ChangeSite(Tenements,true,true,true);
    else if(!same || !Owner.Site->EnterDistrict()) Owner.ChangeSite(Map,true,true);
}
void FGame::Surround()
{
    if(Stage)return;
    if(Owner.Site->DistrictId!=Map || Owner.Site->Land)
    {
        Hall.Reset();
        Owner.ChangeSite(Map,false);
    }
    if(!Hall || Hall->Identity!=FObjectKey(Owner.Site.Get())) Hall=MakeShared<FShowroom>(*Owner.Site);
}
void FGame::Preview(double dt)
{
    Surround();
    const double t=Lifetime;
    const int photos[]={1,2,0,0,0};
    Postcard shot=Block(Map).views[photos[Map]];
    if(Map==Granary)shot={{-17.7,-21.,3.1},{.9,1.4,8.6}};
    if(Map==WorksBlock)shot.subject.y-=2.51;
    const auto subject=Unreal(shot.subject);
    const auto eye=Unreal(shot.eye);
    const auto forward=(subject-eye).GetSafeNormal();
    const auto right=(FVector::UpVector^forward).GetSafeNormal();
    const double glide=.395*std::sin(t*.19);
    const auto position=eye+right*glide+forward*.141*std::sin(t*.19+.31);
    Owner.Eye=position*100.;
    Owner.Look=(subject-position+right*.11*std::cos(t*.22)).Rotation();
    FOV=73.f;
    Hall->Frame(Slot,t,Owner.Eye,Owner.Look);
    if(Owner.Wind)Owner.Wind->SetVolumeMultiplier(.112f);
    if(Owner.Draft)Owner.Draft->SetVolumeMultiplier(.041f);
    if(Owner.Eaves)Owner.Eaves->SetVolumeMultiplier(.067f);
    if(Owner.RainBed)Owner.RainBed->SetVolumeMultiplier(.137f);
}
}
