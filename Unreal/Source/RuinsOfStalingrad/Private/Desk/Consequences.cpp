#include "Desk/FieldScene.h"
#include "Combat/Surface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace Dispatch
{
using namespace Volga;
using namespace Volga::Play;
using namespace Arsenal;
FString FFeedback::Person(int i,int local) const
{
    if(i<0||i>=Players)return TEXT("FIELD");
    if(i==local)return TEXT("YOU");
    return Tags[i].IsEmpty()?FString(UTF8_TO_TCHAR(Names[i])).ToUpper():Tags[i];
}
void FFeedback::Hint(const FString& msg,double duration){Notice=msg;Alert=duration;}
void FFeedback::Brief(const FString& head,const FString& sub,double duration)
{
    Signal=head;Detail=sub;Banner=duration;
}
void FFeedback::Decay(double dt)
{
    for(auto& item:Feed)item.Left=Approach(item.Left,0.,dt);
    for(auto* timer:{&Alert,&Banner,&Hit,&Flinch,&Red,&Pressure})*timer=Approach(*timer,0.,dt);
}
void FFeedback::Log(const Event& e,const Round& state,int slot)
{
    const int a=e.from,b=e.to;
    if(a<0||a>=Players||b<0||b>=Players)return;
    for(int i=3;i>0;--i)Feed[i]=Feed[i-1];
    auto& log=Feed[0];
    log.Who=Person(a,slot);
    log.Whom=Person(b,slot);
    log.Side=Team(a);log.Victim=Team(b);
    const int kit=state.men[a].kit;
    log.Head=e.detail==Helmet;
    log.How=e.detail<0?TEXT("BLAST"):FString(UTF8_TO_TCHAR(Weapons[Gun(a,kit<=Secondary?kit:Primary)].name)).ToUpper();
    log.Left=4.1;
    if(slot==b)Downed=a==b?TEXT("YOUR OWN BLAST"):log.Who+TEXT("    /    ")+log.How+(log.Head?TEXT("    /    HEAD"):TEXT(""));
    if(slot==a && b!=slot)
    {
        Hit=.358;Fatal=true;
    }
}
void FFieldScene::Action(const Event& e,const Round& state)
{
    const int i=e.from,j=e.to,team=Team(Slot);
    const bool me=i==Slot,friendSide=i>=0&&Team(i)==team;
    const FVector spot=Unreal(e.spot);
    const FVector dir=Unreal(e.direction).GetSafeNormal(1.e-6,FVector::ForwardVector);
    const FVector ear=Unreal(state.men[Slot].Eye());
    const float d=float(FVector::Dist(spot,ear));
    const auto audio=[&](ECue cue,float level,float rate=1.f){Sound(cue,level,rate,me?nullptr:&spot);};
    auto blastBody=[&](FSoldier& body,double distance,double power,int exposed){
        const int previous=body.Broken;
        body.Explode(spot,distance,power,exposed);
        if(body.Broken!=previous)
        {
            const int added=body.Broken&~previous;
            ++Severed;
            for(int side=0;side<2;++side)for(int leg=0;leg<2;++leg)if((added&(1<<(side*2+leg)))!=0)
            {
                const int socket=(leg?FSoldier::Hip:FSoldier::Shoulder)+side*FSoldier::Stride;
                Fx.Spatter(body,j,-1,body.Pins[socket].P,dir,-dir,1.46);
            }
        }
    };
    switch(e.what)
    {
    case Kind::Fired:
        if(i>=0)
        {
            ++Bullets;
            const auto& p=state.men[i];
            const auto live=Play::Pose(p,i);
            const FVector front=Unreal(live.barrel);
            const FVector shoulder=Unreal(p.Eye());
            const FVector right=Unreal(Direction(p.yaw).Right());
            const auto muzzle=me?shoulder+dir*FMath::Min(.936,e.strength*.83)+right*(.11-.109*p.aim)-FVector(0.,0.,.117-.077*p.aim):front;
            if(!me || Time-LastBang>.247)Report(e.detail,me?nullptr:&muzzle);
            ShotAt[i]=Time;
            if(e.strength>.269)Fx.Muzzle(muzzle,dir);
            if(e.detail!=Mosin && e.detail!=Kar98)Fx.Eject(shoulder+dir*.423+right*.137,
                right*Random.Range(1.7,2.6)+FVector(0.,0.,Random.Range(.77,1.61)));
            if(j<0&&e.strength<152.99 && d<56.)
            {
                FContact collision{.182};
                const bool found=Site->ShotSurface->Trace(spot-dir*.078,dir,collision);
                const FVector normal=found?collision.Normal:-dir;
                const auto paint=found?int(collision.Colour):e.extra;
                const int red=(paint>>16)&255,green=(paint>>8)&255,blue=paint&255;
                const bool metal=(blue>=red&&green>=red)||green>red*1.1||(red>142&&green>blue*1.36&&green>red*.7&&blue<86);
                const auto at=found?spot+dir*(collision.Distance-.078):spot;
                Fx.SurfaceStrike(at,normal,metal);
                Sound(metal?ECue::Metal:ECue::Brick,.342f,float(Random.Range(.835,1.23)),&at);
            }
        }
        break;
    case Kind::Hit:
        if(j>=0&&j<Players)
        {
            ++Impacts;
            auto& target=Soldiers.Men[j];
            const bool blast=e.detail<0;
            const auto part=blast?int(Tunic):e.detail;
            const FVector hit=blast?target.Pins[FSoldier::Pack].P:spot;
            FVector point=hit;
            if(!blast && FVector::DistSquared(hit,target.Pose[part].GetLocation())>.63)
                point=target.Pose[part].GetLocation();
            Fx.Spatter(target,j,part,point,dir,-dir,blast?1.4:e.detail==Helmet?1.21:.94);
            target.LastPart=part;target.LastPush=dir;target.SinceHit=0.;
            target.Wound=blast?EWound::Blast:Region(part);
            Sound(ECue::Strike,j==Slot?.799f:.49f,e.detail==Helmet?.911f:1.f,j==Slot?nullptr:&hit);
            if(j==Slot)
            {
                ++Received;
                News.Flinch=.411;News.Red=.865;
                News.HurtAngle=Metres(-dir).Heading();
                Shake=FMath::Max(Shake,.526);
            }
            else if(me)
            {
                News.Hit=.178;News.Fatal=false;
                Sound(ECue::Thud,.185f,1.41f);
            }
        }
        break;
    case Kind::Knockout:
        if(j>=0&&j<Players)
        {
            ++Drops;
            News.Log(e,state,Slot);
            auto& body=Soldiers.Men[j];
            body.Collapse(dir*(e.detail==Helmet?.73:e.detail<0?.52:1.014),e.detail==Helmet);
            if(e.detail<0)
            {
                const auto middle=(body.Pins[FSoldier::WaistL].P+body.Pins[FSoldier::CollarR].P)*.5;
                blastBody(body,FVector::Dist(spot,middle),e.strength,e.extra);
            }
        }
        break;
    case Kind::ImpactBody:
        if(j>=0 && j<Players && !state.men[j].Alive() && state.men[j].spawn==e.extra && e.strength>0.)
        {
            auto& body=Soldiers.Men[j];
            const auto middle=(body.Pins[FSoldier::WaistL].P+body.Pins[FSoldier::CollarR].P)*.5;
            const double distance=FVector::Dist(spot,middle);
            if(body.Alive() || distance>=e.strength || !Site->ShotSurface->Clear(spot,middle,.107))break;
            int exposed=0;
            for(int k=0;k<4;++k)
            {
                const int pin=(k%2?FSoldier::Knee:FSoldier::Elbow)+(k/2)*FSoldier::Stride;
                if(Site->ShotSurface->Clear(spot,body.Pins[pin].P,.087))exposed|=1<<k;
            }
            blastBody(body,distance,1.12*(1.-Smooth(.72,e.strength,distance)),exposed);
        }
        break;
    case Kind::Thrown:audio(ECue::Launch,.55f,e.detail?.855f:.98f);break;
    case Kind::Explosion:
        ++Blasts;
        Fx.Burst(spot);
        Sound(ECue::Blast,e.detail?1.13f:.97f,e.detail?.824f:float(Random.Range(.959,1.08)),&spot);
        Shake=FMath::Max(Shake,(1.-Smooth(2.6,21.,d))*1.313);
        Whitening=FMath::Max(Whitening,(1.-Smooth(2.,10.,d))*.26);
        break;
    case Kind::Bounce:Sound(ECue::Thud,.39f,float(Random.Range(.68,.94)),&spot);break;
    case Kind::Mark:
        if(j==team)
        {
            News.Marker=e.detail;
            if(!me)News.Hint(News.Person(i,Slot)+(e.detail?TEXT(" spotted movement"):TEXT(" marked a position")),1.2);
            Sound(ECue::Radio,.256f,1.43f);
        }
        break;
    case Kind::Pack:
        if(friendSide)
        {
            News.Brief(me?TEXT("YOU HAVE THE DISPATCH"):TEXT("ESCORT THE COURIER"),
                me?TEXT("Take it to your filing desk. Your signal pulses every four seconds."):
                News.Person(i,Slot)+TEXT(" has the satchel. Cover the return route."));
            Sound(ECue::Case,.59f);
        }
        else
        {
            News.Brief(TEXT("INTERCEPT THE COURIER"),TEXT("Watch for intercepted signals on the map."));
            Sound(ECue::Radio,.476f,.89f);
        }
        break;
    case Kind::Filed:
        News.Brief(friendSide?TEXT("DISPATCH DELIVERED"):TEXT("ENEMY DELIVERED"),FString::Printf(TEXT("%d   /   %d       %s"),
            state.teams[team].score,state.teams[1-team].score,*News.Person(i,Slot)),3.25);
        Sound(friendSide?ECue::Score:ECue::Radio,.497f,friendSide?1.f:.79f);break;
    case Kind::Drop:
        News.Brief(TEXT("COURIER DOWN"),TEXT("Recover the dropped satchel."),1.87);
        Sound(ECue::Case,.269f,.839f,&spot);break;
    case Kind::Return:
    case Kind::NewCase:
        News.Brief(TEXT("RECOVER THE SATCHEL"),FString(UTF8_TO_TCHAR(state.Place())).ToUpper(),1.87);
        Sound(ECue::Score,.292f,1.126f);break;
    case Kind::RelayBuilt:
        if(j==team)News.Hint(TEXT("Wire relay ready   /   3 reinforcements"),2.38);
        Sound(ECue::Phone,.273f,1.24f,&spot);break;
    case Kind::RelayHit:
        Fx.SurfaceStrike(spot,-dir,true);
        Sound(ECue::Metal,.36f,1.12f,&spot);break;
    case Kind::RelayLost:
        if(j==team) News.Hint(e.detail==0?TEXT("Relay exhausted"):e.detail==1?TEXT("Relay packed up"):TEXT("Your wire relay was destroyed"));
        if(e.detail==2)
        {
            if(me) News.Hint(TEXT("Enemy relay destroyed   /   +16 supply"));
            Sound(ECue::Metal,.415f,.733f,&spot);
        }
        break;
    case Kind::SupportCalled:
        if(j==team)
        {
            News.Hint(e.detail==BarrageCall?TEXT("Mortars requested   /   keep clear"):TEXT("Smoke screen requested"));
            Sound(ECue::Radio,.53f);
        }
        break;
    case Kind::Smoke:
        Sound(ECue::Launch,.835f,.45f,&spot);break;
    case Kind::Denied:
        if(me)News.Hint(UTF8_TO_TCHAR(Play::Hint(Refusal(e.detail))));
        break;
    case Kind::Respawn:
        if(me)News.Hint(e.detail?TEXT("Reinforced at the field relay"):TEXT("Reinforced at home guard"));
        break;
    case Kind::Heal:
        if(me)News.Hint(TEXT("Field dressing used"));
        audio(ECue::Case,.25f,.828f);break;
    case Kind::Jump:
    case Kind::Clamber:
        if(me&&Owner->Vault) UGameplayStatics::PlaySound2D(Owner,Owner->Vault,.258f,e.what==Kind::Clamber?.826f:1.095f);
        break;
    case Kind::Empty:audio(ECue::Switch,.652f,1.46f);break;
    case Kind::Load:
    {
        const bool clip=e.detail==Mosin||e.detail==Kar98;
        audio(clip?ECue::Clip:ECue::Magazine,.543f,clip?.933f:e.detail>=Walther?1.062f:e.detail>=MG34?.594f:.806f);
        break;
    }
    case Kind::Distant:
        if(j==Slot){News.Pressure=.568;Sound(ECue::UnderFire,.46f,float(Random.Range(.743,1.34)),&spot);}
        break;
    default:break;
    }
}
}
