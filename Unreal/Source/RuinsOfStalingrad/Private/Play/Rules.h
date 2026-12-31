#pragma once
#include "Play/Arena.h"
#include "Art/FigureKit.h"

namespace Volga::Play
{
constexpr int Players=6;
constexpr double TickTime=.02;
constexpr int TickRate=50;
constexpr double DownTime=10.,ReturnTime=3.,HomeRadius=5.66;
constexpr int Goal=3, RoundTime=420;
constexpr int Packets=12, Bursts=8;
constexpr double FragDelay=3.12,FullThrow=.58,ThrowFollow=.32;
constexpr double ObjectiveReach=1.65;
enum Role { Leader, Rifle, Gunner };
enum Weapon { MP40, Shpagin, Kar98, Mosin, MG34, Degtyaryov, Walther, Tokarev, Frag, WeaponCount };
enum Equipment { Primary, Secondary, Bomb, SmokeCall, BarrageCall, EquipmentCount };
enum Posture { Upright, Crouched, Prone };
enum Phase { Forming, Muster, Active, Overtime, Victory };
enum Flags : uint16_t
{
    HoldTrigger=1, AimIn=2, Sprint=4, LeanLeft=8, LeanRight=16, HoldDuck=32,
    Dress=64, ShortLob=128, FitCharge=256
};
enum Actions : uint16_t
{
    FirePress=1, JumpPress=2, ToggleLow=4, ToggleProne=8, LoadPress=16,
    BringPrimary=32, BringSidearm=64, BringFrag=128, BringSmoke=256, BringBarrage=512,
    NextKit=1024, PreviousKit=2048, MarkPress=4096, RelayPress=8192, SpawnPress=16384,
    ReleaseThrow=32768
};
constexpr int KitMask=BringPrimary|BringSidearm|BringFrag|BringSmoke|BringBarrage|NextKit|PreviousKit;
enum class AirRequest : uint8_t { None, QuickDive, MapDive, MapPass, MapMortars, MapArtillery };
struct Input
{
    uint32_t serial=0,seen=0;
    double yaw=0.,pitch=0.,forward=0.,strafe=0.;
    uint16_t held=0,tap=0;
    // Only the Twin Houses protocol carries these. The server supplies
    // the actor, room, elevation, spread, fuse and structural outcome.
    AirRequest air=AirRequest::None;
    Vec mark{};
    bool Down(int k) const {return (held&k)!=0;}
    bool Press(int k) const {return (tap&k)!=0;}
};
struct Firearm
{
    const char* name;
    int clip,spares;
    double period,reload,damage,falloff,kick,scatter,scale;
    bool automatic;
};
inline constexpr Firearm Weapons[]={
    {"MP 40",32,5,.104,2.29,40.,.37,.69,.0017,.988,true},
    {"PPSh-41",71,2,.071,3.28,31.,.44,.82,.0025,.956,true},
    {"Kar98k",5,9,1.04,2.63,108.,.13,2.93,.00018,1.,false},
    {"Mosin 91/30",5,9,1.11,2.58,111.,.15,2.86,.00018,1.,false},
    {"MG 34",50,4,.079,4.33,65.,.22,1.04,.00148,.874,true},
    {"DP-27",47,4,.106,3.77,68.,.20,1.13,.00154,.881,true},
    {"P38",8,3,.206,1.69,37.,.426,1.09,.00108,1.,false},
    {"TT-33",8,3,.207,1.731,39.,.43,1.19,.00112,1.,false},
    {"FRAGMENTATION",2,0,.92,0.,0.,0.,0.,0.,1.,false}
};
static_assert(std::size(Weapons)==WeaponCount);
constexpr int Team(int i){return i&1;}
constexpr int Class(int i){return i/2;}
constexpr int Gun(int i,int kit){return kit==Primary?i:kit==Secondary?int(Walther)+Team(i):int(Frag);}
inline constexpr const char* Sides[]={"GERMANY","SOVIET UNION"};
inline constexpr const char* Roles[]={"SQUAD LEAD","RIFLEMAN","SUPPORT"};
inline constexpr const char* Names[]={"Falk","Boris","Otto","Lev","Emil","Viktor"};
struct Stats {int kills=0,deaths=0,delivered=0,assists=0;};
struct Man
{
    Vec pos,velocity;
    // A charge placement is a pose target in a Twin Houses snapshot.
    Vec fixture;
    int fastening=0;
    Vec climbFrom,climbTo;
    // Optional terrain support for lying on sloping rubble or crater walls.
    struct SupportHeights {double hip=0.,head=0.,knee[2]{},ankle[2]{};} support;
    double yaw=0.,pitch=0.,lean=0.,leanRoom=0.,height=FullHeight,stride=0.,nose=.08;
    double climb=0.,climbLength=0.,aim=0.,breath=1.,pitchKick=0.,yawKick=0.;
    double cooldown=0.,change=0.,load=0.,arm=0.,aid=0.,lastShot=5.,lastHit=9.;
    double knocked=0.,protection=0.,suppressed=0.,markWait=0.;
    int stance=Upright,kit=Primary,hp=100;
    int ammo[3]{},reserve[2]{};
    int spawn=0;
    // Short press buffers in simulation ticks. Clear them when changing hands.
    int fireGrace=0,loadGrace=0;
    bool grounded=true,running=false,duck=false,flat=false,steady=false;
    bool dressing=true,throwing=false,underhand=false,preferHome=false;
    bool Alive() const {return hp>0;}
    bool Low() const {return stance==Crouched;}
    bool Down() const {return stance==Prone;}
    bool Releasing() const {return !throwing && arm>0. && kit==Primary;}
    bool Climbing() const {return climbLength>0.;}
    double Eyes() const
    {
        const double t=Clamp((height-FlatHeight)/(LowHeight-FlatHeight));
        const double v=Clamp((height-LowHeight)/(FullHeight-LowHeight));
        return FlatEye+(LowEye-FlatEye)*t+(HumanEye-LowEye)*v;
    }
    Vec Eye() const
    {
        const double tilt=lean*leanRoom;
        return pos+Up*(Eyes()+support.head-.053*tilt*tilt)+Direction(yaw).Right()*(.336*tilt)+
            Direction(yaw)*nose;
    }
    bool Safe() const {return protection>0.;}
};
struct Device
{
    Vec pos;
    int hp=0,uses=0;
    double lock=0.;
    bool jammed=false;
    bool Exists() const {return hp>0 && uses>0;}
};
struct Signal
{
    Vec pos;
    double duration=0.;
    int author=-1;
};
struct Support
{
    Vec target;
    double delay=0.,cool=0.;
    int kind=0,barrage=0;
};
struct Squad
{
    Device wire;
    Signal ping,trace;
    Support call;
    int bank=48,score=0;
    bool mortarSpent=false;
};
struct Charge
{
    Vec pos,velocity;
    double time=0.;
    int owner=-1;
    bool rest=false;
};
struct Fog
{
    Vec pos;
    double time=0.;
    double RadiusNow() const {return 3.73*Smooth(0.,1.4,14.-time)*Smooth(0.,2.32,time);}
};
struct Round
{
    int map=0,phase=Forming,winner=-1;
    uint32_t tick=0;
    double clock=0.;
    std::array<Man,Players> men;
    std::array<Stats,Players> stats;
    std::array<Squad,2> teams;
    std::array<Charge,Packets> charges;
    std::array<Fog,Bursts> clouds;
    int parcel=0,carrier=-1;
    Vec bag;
    double loose=0.,refresh=0.,pulse=0.;
    bool Live() const {return phase==Active||phase==Overtime;}
    bool tramStarts=false; // The Twin Houses mode uses the ends of the tram line.
    bool InHome(int i) const {return (men[i].pos-Block(map,tramStarts).Home(Team(i))).FlatSq()<Square(HomeRadius);}
    const char* Place() const {return Block(map).places[parcel];}
};
enum class Kind : uint8_t
{
    Fired,Hit,Thrown,Explosion,Knockout,Respawn,Bounce,Mark,Pack,Drop,Filed,NewCase,
    RelayBuilt,RelayHit,RelayLost,SupportCalled,Smoke,Denied,Return,Heal,Jump,Clamber,Empty,Load,
    Distant,ImpactBody
};
enum class Refusal { Blocked, NoSupply, Cooling, Already, Restricted, Overhead, Invalid, Jammed, Distance, LeadOnly, Spent, TooClose, Shelter, Accepted };
struct Event
{
    Kind what=Kind::Fired;
    int from=-1,to=-1,detail=0,extra=0;
    Vec spot{},direction{};
    double strength=0.;
};
using Events=std::vector<Event>;
struct Angles
{
    double yaw,pitch;
    Vec Ray() const {return Direction(yaw,pitch);}
};
Angles Sight(const Man& p,int slot,uint32_t tick);
void Locomotion(Man& p,int slot,const Arena& stage,const Input& cmd,bool carrying);
void Equip(Man& p,int slot);
void Select(Man& p,int slot,const Input& cmd);
void Prepare(Man& p,int slot,const Input& cmd);
bool PeekShot(Man& p,int slot,const Input& cmd);
void Kick(Man& p,int slot,uint32_t tick);
bool AdvanceCharge(Charge& bomb,const Arena& stage,double dt);
Charge Prime(const Man& p,int slot,uint32_t tick);
bool Obscured(Vec a,Vec b,const Round& game);
const char* Hint(Refusal refusal);
struct Skeleton
{
    Vec pelvis,spine,hip[2],knee[2],ankle[2],toe[2],shoulder[2],elbow[2],hand[2],neck,head;
    Vec rifle,barrel,stock;
    Vec right;
};
Skeleton Pose(const Man& p,int slot);
struct Strike
{
    int part=-1;
    double distance=200.;
};
bool TracePerson(Vec eye,Vec dir,const Skeleton& rig,Strike& result);
double SegmentDistanceSq(Vec p,Vec a,Vec b);
}
