#include "Desk/HouseSite.h"
#include "Desk/DispatchGame.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Misc/App.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Breakage;
void FHouseSite::Init(AWorksSite& site,Works& works,UMaterialInterface* material)
{
    Site=&site;
    Damp=material;
    Shell=MakeShared<Structure>();
    Shell->Split(works);
    PavingBase=site.MakeSection(Shell->Pavement({}).main,Damp);
    Block=MakeShared<Works>();
    Block->district=Tenements;
    Block->collapseSite=true;
    Block->main=works.main;
    Block->solid=works.solid;
    Laundry=site.MakeSection(Shell->line.main,Damp);
    for(int i=0;i<Tram::Count;++i)Car[i]=site.MakeSection(Shell->wagon[i].main,Damp);
    for(int i=0;i<Sections;++i)
    {
        Wall[i]=site.MakeSection(Shell->part[i].main,Damp);
        Bulbs[i]=site.MakeSection(Shell->part[i].glow,site.Hot,false);
    }
    Flash=NewObject<UPointLightComponent>(&site);
    Flash->SetMobility(EComponentMobility::Movable);
    Flash->SetLightColor(FLinearColor(1.f,.386f,.127f));
    Flash->SetCastShadows(false);
    Flash->SetIntensityUnits(ELightUnits::Candelas);
    Flash->SetIntensity(0.f);
    Flash->SetAttenuationRadius(2130.f);
    Flash->SetSourceRadius(231.f);
    Flash->RegisterComponent();
    Plane.Init(site,DiveBomber(),site.Paint,1,true);
    Pair.Init(site,TwinEngine(),site.Paint,1,true);
    Soviet.Init(site,TwinEngine(true),site.Paint,1,true);
    Prop.Init(site,Propeller(),site.Paint,2);
    Bomb.Init(site,BombCasing(),site.Paint,Drops);
    Bag.Init(site,ChargeBag(),site.Paint,1,true);
    Kit.Init(site,ChargeBag(),site.Paint,Play::Players,true);
    if(FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        FParse::Value(FCommandLine::Get(),TEXT("HouseFilm="),Take);
    if(!Cinematic())
    {
        for(int i=0;i<2;++i)Hands[i].Init(site,PlantingHand(i==0),site.Paint,1);
        Sleeves.Init(site,PlantingSleeve(),site.Paint,2);
    }
    Mesh rubble;
    rubble.Box({},{1.81,.978,.813},0x8e5242);
    Bricks.Init(site,rubble,site.Paint,Amount*9,true);
    Mesh cards;
    for(int i=0;i<672;++i)
        cards.Card({0.,-1.,-1.},{0.,1.,-1.},{0.,1.,1.},{0.,-1.,1.},0,0,North);
    auto* mist=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ruins/M_Masonry.M_Masonry"));
    AssetsReady=mist!=nullptr;
    DustCloud=site.MakeSection(cards,mist?mist:site.Soot.Get(),false);
    DustCloud->SetHiddenInGame(true);
    Cards.SetNumZeroed(int(cards.vertices.size()));Tints.SetNumZeroed(Cards.Num());

    for(int k=0;k<9;++k)
    {
        if(k>=3 && k!=8)continue;
        Mesh m;
        constexpr Color colors[]={0x814a36,0x9e7d63,0x373031,0x604f47,0x9b8a7a,0x464141,0xff8929,0xffdc62,0xf58022};
        if(k<2)m.Box({},{1.,.552,.371},colors[k]);
        else if(k==2)m.Box({},{1.,.121,.126},colors[k]);
        else if(k==8)m.Beam({},North,.035,.035,colors[k]);

        Particles[k].Init(site,m,k<3?site.Paint:k<6?site.Soot:site.Hot,448,k<3);
    }
    FParse::Value(FCommandLine::Get(),TEXT("HouseSkip="),Every);
    FParse::Value(FCommandLine::Get(),TEXT("FPS="),Rate);
    Every=FMath::Max(1,Every);
    Rate=FMath::Clamp(Rate,24,120);
    if(Take)
    {
        const bool reel=FParse::Param(FCommandLine::Get(),TEXT("HouseReel"));
        const auto* dir=reel?TEXT("HouseReel"):TEXT("HouseLab");
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("StreetCut")))
            dir=reel?TEXT("StreetReel"):TEXT("StreetScout");
#endif
        Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/dir/FString::Printf(TEXT("Take%d"),Take));
        IFileManager::Get().MakeDirectory(*Folder,true);
    }
}
void FHouseSite::SetCar(Tram::Mask lost,const Craters& holes)
{
    if(CarMask==lost && (!lost || CarHoles==holes.size()))return;
    CarHoles=holes.size();
    CarMask=lost;
    for(int i=0;i<Tram::Count;++i)if(Car[i])Car[i]->SetHiddenInGame(Tram::Gone(lost,i));
    if(Scrap)Scrap->DestroyComponent();
    Scrap=lost?Site->MakeSection(Wreck(lost,holes).main,Damp):nullptr;
}
void FHouseSite::Clear()
{
    SetCar(0,{});
    for(auto& c:Chunks)c.Model->DestroyComponent();
    Chunks.Reset();
    Motes.Reset();
    if(PavingNow){PavingNow->DestroyComponent();PavingNow=nullptr;}
    if(WaterNow){WaterNow->DestroyComponent();WaterNow=nullptr;}
    if(PavingBase)PavingBase->SetHiddenInGame(false);
    if(WaterBase)WaterBase->SetHiddenInGame(false);
    for(auto& pile:Piles){if(pile)pile->DestroyComponent();pile=nullptr;}
    for(auto* p:{LastPile,EarlyPile})if(p)p->DestroyComponent();
    LastPile=EarlyPile=nullptr;
    if(Laundry)Laundry->SetHiddenInGame(false);
    for(auto* piece:Wall)if(piece)piece->SetHiddenInGame(false);
    for(auto* light:Bulbs)if(light)light->SetHiddenInGame(false);
    for(const auto& lamp:Lamps)lamp.Key->SetVisibility(true);
    Flash->SetIntensity(0.f);
    DustCloud->SetHiddenInGame(true);
    const auto clear=[](Arsenal::FInstances& pool)
    {
        for(int i=0;i<pool.World.Num();++i)pool.Hide(i);
        pool.Flush();
    };
    for(auto& pool:Particles)clear(pool);
    for(auto* p:{&Plane,&Pair,&Soviet,&Prop,&Bomb,&Bag,&Kit,&Bricks})clear(*p);
    if(ShowingHands)
    {
        for(auto& hand:Hands)clear(hand);
        clear(Sleeves);
        ShowingHands=false;
    }
    Shake=FVector::ZeroVector;
    LastBrick=0;
}
void FHouseSite::Start(const Failure& hit)
{
    Fall=hit;
    const auto side=hit.strike.side;
    const double outward=side==West17?1.:-1.;
    Random dice{4133u+Fall.end.seed};
    for(auto& c:Chunks)c.Model->DestroyComponent();
    Chunks.Reset();
    for(auto& part:Shell->Fragments(hit))
    {
        auto* component=Site->MakeSection(part.skin,Damp);
        component->SetHiddenInGame(true);
        auto p=Unreal(part.pivot);
        int drop=0;
        for(int i=1;i<hit.strike.Count();++i)
            if((part.pivot-hit.strike.At(i)).Sq()<(part.pivot-hit.strike.At(drop)).Sq())drop=i;
        const auto at=hit.strike.At(drop);
        const double radius=(p-Unreal(at)).Size();
        const double force=1.-Smooth(0.,9.,radius);
        const bool metal=part.owner>=Amount;
        const bool ground=metal?p.Z<.8:Level(part.owner)==Lower;
        const FVector motion=metal?FVector(dice.Range(-1.7,1.7)+(p.X-at.x)*1.7,
            dice.Range(-1.4,1.4)+(p.Y-at.y)*2.4,dice.Range(1.38,3.08)):FVector(dice.Range(-1.3,1.3)+force*(p.X-at.x)*.85,outward*Outward(RowOf(part.owner))*(dice.Range(-.46,2.19)+force*3.39),
            dice.Range(-1.1,.3)+force*2.61);
        const FVector axis(dice.Range(-2.,2.),dice.Range(-1.7,1.6),dice.Range(-1.3,1.35));
        Chunks.Add({component,part.owner,p,motion,axis,ground?.47:FMath::Clamp(.37*std::sqrt(p.Z),.49,1.33)});
    }
    if(LastPile)LastPile->DestroyComponent();
    if(EarlyPile)EarlyPile->DestroyComponent();
    auto& pile=Piles[side];
    LastPile=pile;
    EarlyPile=nullptr;
    pile=nullptr;
    const auto frames=hit.Timeline();
    FirstLanding=FinalLanding=0.;
    for(const auto& frame:frames)
    {
        if((frame.ground.lost&hit.changed).none())continue;
        if(!FirstLanding)FirstLanding=frame.tick*.02;
        if(frame.ground.lost==hit.end.lost)
        {
            FinalLanding=frame.tick*.02;
            break;
        }
        else if(!EarlyPile)
        {
            EarlyPile=Site->MakeSection(Debris(side,frame.ground).main,Damp);
            if(EarlyPile)EarlyPile->SetHiddenInGame(true);
        }
    }
    if(hit.changed.any())
    {
        pile=Site->MakeSection(Debris(side,hit.end).main,Damp);
        if(pile)pile->SetHiddenInGame(true);
    }
    else Swap(pile,LastPile);
    for(auto& pool:Particles)for(int j=0;j<pool.World.Num();++j)pool.Hide(j);
    Motes.Reset();
    int counts[9]{};
    auto spawn=[&](int k,FVector p,FVector v,FVector s,double at,double time)
    {
        if((k<3 || k==8) && counts[k]>=Particles[k].World.Num())return;
        Motes.Add({k,counts[k]++,p,v,s,at,time,dice.Range(-13.,13.)});
    };
    auto cloud=[&](FVector p,double delay,double amplitude,int count)
    {
        for(int k=0;k<count;++k)
        {
            const auto dir=Unreal(Direction(dice.Unit()*2.*Pi,dice.Range(-.34,1.14)));
            const double r=dice.Range(.53,1.83)*amplitude;
            auto start=p+dir*dice.Range(.01,1.23)*amplitude;
            spawn(k%4==0?5:k%3?3:4,start,dir*dice.Range(1.4,7.9)*amplitude+FVector(0.,.91,.97),
                FVector(r,r*dice.Range(.72,1.32),r*.91),delay+dice.Unit()*.275,dice.Range(1.92,4.14));
        }
    };
    for(int i=0;i<Amount;++i)if(hit.changed[i])
    {
        const double t=hit.detaches[i]*.02;
        const double h=Level(i)==Roof?7.97:Level(i)==Room?4.86:Level(i)==Lower?1.5:3.23;
        const double face=Center(RowOf(i)),out=Outward(RowOf(i));
        const auto p=Unreal(Orient(side,{Width*Bay(i),face+.23*out,h}));
        cloud(p,t,.72,7);
        if(t>.41)cloud(p-FVector(0.,0.,.88),t-.36,.28,5);
        cloud(FVector(p.X,outward*(face+out*1.06),.53),t+std::sqrt(h*.16),1.06,13);
        for(int j=0;j<43;++j)
        {
            const auto dir=Unreal(Orient(side,Direction(out*dice.Range(-.1,Pi+.1),dice.Range(-.59,1.20))));
            const double r=dice.Range(.074,.416);
            const int k=j%9==0?2:j%2;
            spawn(k,p+FVector(dice.Range(-1.94,1.94),dice.Range(-1.,.1),dice.Range(-1.,1.)),
                dir*dice.Range(1.03,9.4),FVector(k==2?r*2.66:r),t+dice.Range(0.,.18),dice.Range(2.2,4.26));
        }
    }
    for(int i=0;i<Tram::Count;++i)if(Tram::Gone(hit.carriage.added,i))
    {
        const auto centre=Unreal(Tram::Pivot(i));
        const double t=.02*hit.carriage.tick[i];
        cloud(centre,t,.52,6);
        for(int j=0;j<12;++j)
        {
            const auto dir=Unreal(Direction(dice.Unit()*2.*Pi,dice.Range(.02,1.3)));
            spawn(8,centre+dir*.33,dir*dice.Range(2.3,9.7),FVector(.145,.62,.59),t+dice.Unit()*.22,.22+dice.Unit()*.34);
        }
    }
    for(int drop=0;drop<hit.strike.Count();++drop)
    {
        const double time=drop*hit.strike.Gap()*.02;
        const bool mortar=hit.strike.source==Source::Mortars;
        const bool heavy=hit.strike.source==Source::Artillery;
        const auto p=Unreal(hit.strike.At(drop));
        const double effect=heavy?.61:mortar?.295:hit.strike.source==Source::Dive?1.:hit.strike.source==Source::Pass?.51:.41;
        cloud(p,time,effect*1.59,mortar?31:53);
        if(mortar || std::any_of(hit.cuts.begin(),hit.cuts.end(),[drop,&hit](const Crater& c){return c.tick==drop*hit.strike.Gap();}))
        {
            // Throw soil and pieces of broken pavement up and out of
            // the hole. Reserve the bright streaks for the initial flash.
            for(int j=0;j<(mortar?16:heavy?55:94);++j)
            {
                const auto dir=Unreal(Direction(dice.Range(0.,2.*Pi),dice.Range(.32,1.28)));
                const double size=dice.Range(.042,.27)*(mortar?.55:heavy?.82:1.);
                const auto start=p+dir*dice.Range(.18,1.31);
                spawn(j%3?1:0,start,dir*(dice.Range(3.22,11.48)*(.48+.52*effect)),
                    FVector(size,size*1.2,size),time+dice.Unit()*.17,dice.Range(.58,1.52));
            }
        }
        for(int j=0;j<(mortar?55:heavy?99:hit.strike.source==Source::Pass?106:156);++j)
        {
            auto dir=Unreal(Direction(2.*Pi*dice.Unit(),dice.Range(-1.31,1.54)));
            spawn(8,p,dir*effect*dice.Range(6.,28.),FVector(dice.Range(.128,.99)),time+dice.Unit()*.103,dice.Range(.21,.76));
            if(j<31)spawn(j%3?6:7,p,dir*effect*dice.Range(5.,18.),FVector(dice.Range(.83,2.9)*effect),
                time+dice.Unit()*.05,dice.Range(.179,.443));
        }
    }
}
void FHouseSite::Show(double t)
{
    Sortie(t);
    const auto side=Fall.strike.side;
    const auto drop=FMath::Clamp(int(t/(Fall.strike.Gap()*.02)),0,Fall.strike.Count()-1);
    const auto p=Unreal(Fall.strike.At(drop));
    const double aTime=t-drop*Fall.strike.Gap()*.02;
    const double shock=Smooth(-.015,.017,aTime)*(1.-Smooth(.024,.323,aTime));
    const double force=Fall.strike.source==Source::Artillery?.57:Fall.strike.source==Source::Mortars?.23:Fall.strike.source==Source::Pass?.4:Fall.strike.source==Source::Dive?1.:.316;
    Flash->SetWorldLocation((p+Unreal(Fall.strike.normal)*.66+FVector(0.,0.,.42))*100.);
    Flash->SetIntensity(float(23400.*shock*force));
    Shake=FVector(std::sin(66.*t),std::cos(t*49.),std::sin(81.*t))*
        (aTime<0.?0.:.116*std::exp(-3.5*aTime)+.034*std::exp(-.89*aTime))*force;
    const int frameTick=int(std::floor(t*50.+.00001));
    SetCar(Fall.carriage.At(frameTick),Trial.craters);
    const auto gone=(Fall.end.lost&~Fall.changed)|Fall.At(frameTick);
    auto homes=Trial.structures;
    homes[side].lost=gone;
    if(Laundry)Laundry->SetHiddenInGame(!LineAttached(homes));
    for(int i=0;i<Amount;++i)
    {
        const int k=Breakage::Piece(side,i);
        if(Wall[k])Wall[k]->SetHiddenInGame(gone[i]);
        if(Bulbs[k])Bulbs[k]->SetHiddenInGame(gone[i]);
    }
    for(const auto& lamp:Lamps)
        lamp.Key->SetVisibility(!homes[lamp.Value/Amount].lost[lamp.Value%Amount]);
    if(auto* pile=Piles[side])pile->SetHiddenInGame(Fall.changed.any() && t<FinalLanding);
    if(EarlyPile)EarlyPile->SetHiddenInGame(t<FirstLanding || t>=FinalLanding);
    if(LastPile)LastPile->SetHiddenInGame(t>=FirstLanding);
    for(auto& c:Chunks)
    {
        const double a=t-.02*Fall.Release(c.Id);
        const bool show=a>=0. && a<c.Life;
        c.Model->SetHiddenInGame(!show);
        if(!show)continue;
        const auto q=FQuat(c.Spin.GetSafeNormal(),a*c.Spin.Size()*(.51+.71*a));
        const auto scale=1.-Smooth(c.Life*.63,c.Life,a);
        const auto move=c.Flight*a+FVector(0.,0.,-5.37*a*a);
        c.Model->SetWorldTransform(FTransform(q,(c.Origin+move-q.RotateVector(c.Origin)*scale)*100.,FVector(scale)));
    }
    for(auto& m:Motes)
    {
        if(m.Type>=3 && m.Type<8)continue;
        auto& set=Particles[m.Type];
        const double a=t-m.Delay,w=a/m.Life;
        if(w<0. || w>=1.){set.Hide(m.Index);continue;}
        FVector loc,size=m.S;
        auto spin=FRotator(m.Turn,m.Turn*33.,m.Turn*19.);

        loc=m.P+m.V*a;
        loc.Z-=5.51*a*a;
        const double landing=(m.V.Z+std::sqrt(m.V.Z*m.V.Z+22.04*FMath::Max(.01,m.P.Z)))/11.02;
        double elapsed=a;
        if(a>landing)
        {
            const auto extra=a-landing;
            elapsed=landing+.27*(1.-std::exp(-3.*extra));
            loc=m.P+m.V*elapsed;
            loc.Z=.041+m.S.X*.126+std::abs(std::sin(extra*9.1))*std::exp(-3.7*extra)*.74;
        }
        spin=FRotator(m.Turn*31.,128.,m.Turn*17.)*elapsed;
        if(m.Type==8)spin=m.V.Rotation();
        size*=1.-Smooth(.61,1.,w);
        set.Set(m.Index,FTransform(spin,loc,size));
    }
    for(auto& part:Particles)part.Flush();
    Clouds(t);
}
void FHouseSite::Clouds(double t)
{
    int n=0;
    for(const auto& m:Motes)
    {
        if(m.Type<3||m.Type>=8)continue;
        const double a=t-m.Delay,w=a/m.Life;
        if(w<0. || w>=1. || n+4>Cards.Num())continue;
        const bool fire=m.Type>5;
        const double drag=fire?6.9:1.88;
        FVector loc=m.P+m.V*((1.-std::exp(-drag*a))/drag)+FVector(-.69*a,.43*a,.437*a);
        if(!fire)loc.Z=FMath::Max(.08,loc.Z);
        auto axis=(Viewer-loc).GetSafeNormal();
        const FVector right=FVector::CrossProduct(FVector::UpVector,axis).GetSafeNormal();
        const FVector up=FVector::CrossProduct(axis,right);
        const double roll=m.Turn*(1.+.058*a);
        const double size=(fire?1.34:.97+1.23*std::sqrt(a))*Smooth(-.041,fire?.065:.37,a);
        const auto x=(right*std::cos(roll)+up*std::sin(roll))*(m.S.X*size);
        const auto y=(up*std::cos(roll)-right*std::sin(roll))*(m.S.Y*size);
        const double opacity=(fire?.97:.513)*(1.-Smooth(fire?.25:.134,1.,w));
        const double hue=fire?(m.Type==7?.991:.81):(m.Type==3?.289:m.Type==4?.514:.043);
        const auto paint=FColor(uint8(255*opacity),uint8((m.Turn+13.)*9.79),uint8(255*hue));
        for(int j=0;j<4;++j)
        {
            Cards[n]=(loc+x*((j==1||j==2)?1.:-1.)+y*(j<2?-1.:1.))*100.;
            Tints[n++]=paint;
        }
    }
    DustCloud->SetHiddenInGame(!n);
    if(!n)return;
    while(n<Cards.Num())Cards[n++]=FVector::ZeroVector;
    DustCloud->UpdateMeshSection(0,Cards,{},{},Tints,{});
}
}
