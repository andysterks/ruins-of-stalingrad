#include "Play/Rules.h"

namespace Volga::Play
{
namespace
{
Vec MixPose(Vec a,Vec b,double alpha){return a+(b-a)*alpha;}
Vec Bend(Vec root,Vec tip,Vec pole,double upper,double lower)
{
    const Vec delta=tip-root;
    const Vec axis=Unit(delta);
    const double d=Clamp(delta.Length(),std::abs(upper-lower)+.00001,upper+lower-.00001);
    const double along=(d*d+upper*upper-lower*lower)/(2.*d);
    return root+axis*along+Unit(pole-axis*axis.Dot(pole))*std::sqrt(std::max(0.,upper*upper-along*along));
}
}
Skeleton Pose(const Man& p,int slot)
{
    Skeleton m{};
    const double speed=std::sqrt(p.velocity.FlatSq());
    const double move=p.grounded?Clamp(speed/1.57):0.;
    const double rush=Smooth(2.81,4.32,speed);
    const double flat=1.-Smooth(FlatHeight,LowHeight,p.height);
    const double low=(1.-Smooth(LowHeight,FullHeight,p.height))*(1.-flat);
    const double tilt=p.lean*p.leanRoom;
    const Vec f=Direction(p.yaw),r=f.Right();
    const Vec travel=speed>.03?p.velocity.Flat()*(1./speed):f;
    const double stride=p.stride;
    const double bounce=Square(std::sin(stride))*move*(.036+rush*.035);
    const double hit=Smooth(.0,.069,p.lastHit)*(1.-Smooth(.083,.53,p.lastHit));
    const double clamber=p.Climbing()?std::sin(Pi*p.climb/p.climbLength):0.;
    const double crouch=low*.39;
    const double sway=std::sin(stride)*move;
    const double droop=.888-crouch+bounce-hit*.052;
    const double waistZ=droop*(1.-flat)+(.187+.026*sway)*flat+p.support.hip;
    m.pelvis=p.pos+Up*waistZ-f*(.039+.084*low+.376*flat+.051*rush)+r*(.044*tilt+.014*sway);
    const double lookUp=Smooth(-.11,.53,p.pitch)*p.aim*(1.-flat);
    const double bend=.106+.296*low+.199*rush+.187*hit+1.346*flat+.33*clamber-lookUp*(.088+.111*low)
        -std::atan2(p.support.head-p.support.hip,.702);
    const Vec up=Unit(f*std::sin(bend)+(Up+r*(tilt*.456))*std::cos(bend));
    // A right-handed stance leads with the left shoulder. The torso rotates
    // under the sights so the support arm can reach a long fore-end.
    const bool twoHands=p.kit==Primary && !p.Releasing();
    const double lead=twoHands?(.382+.265*p.aim):.135;
    const double twist=(-lead+.119*sway+.182*hit+.092*rush)*(1.-flat*.625);
    const Vec right=r*std::cos(twist)+f*std::sin(twist);
    m.right=Unit(right-up*right.Dot(up));
    const Vec front=Unit(Cross(m.right,up));
    m.spine=m.pelvis+up*.442+front*.006;
    m.neck=m.pelvis+up*.58+front*.015;
    const double headAngle=Clamp(p.pitch,-.634,.638)-hit*.21-flat*.422;
    m.head=m.neck+Up*(.163*std::cos(headAngle))+f*(.023-.163*std::sin(headAngle));
    const double handling=Clamp((p.lastShot-.065)/.145)*(1.-Smooth(.568,.929,p.lastShot));
    const bool bolt=p.kit==Primary && Class(slot)==Rifle && !p.Releasing();
    const double recoil=(1.-Smooth(.017,.181,p.lastShot))*(p.Down()?.041:.085);
    const double draw=Clamp(p.change/.288);
    const double load=p.load>0.?std::sin(Pi*Clamp(p.load/std::max(.01,Weapons[Gun(slot,p.kit)].reload))):0.;
    const double lower=.294*(1.-p.aim)+.47*rush+.612*load+.48*draw+clamber*.457+p.aid*.26;
    const double pitch=Clamp(p.pitch,-1.18,1.17)-lower*(1.-flat*.78)+recoil;
    const Vec aim=Direction(p.yaw-(.247*(1.-p.aim)+.317*rush+.421*load)*(1.-flat*.81),pitch);
    const Vec side=Unit(aim.Right()),normal=Cross(aim,side);
    m.stock=m.shoulder[1]=m.spine+m.right*.218;
    m.stock+=up*(.059+.044*p.aim)+m.right*(-.054-.065*p.aim)+aim*(.1-recoil);
    const double pistol=p.kit==Secondary?1.:0.;
    m.rifle=m.stock+aim*(.212+.129*pistol)+normal*(.057+.033*pistol);
    m.barrel=m.rifle+aim*(pistol?.321:Class(slot)==Leader?.717:1.046);
    for(int j=0;j<2;++j)
    {
        const double sign=j?1.:-1.;
        const double phase=stride+(j?0.:Pi);
        const double swing=std::max(0.,std::cos(phase))*move;
        const double step=std::sin(phase);
        const double reach=(.337+.118*rush-.089*low)*move*step;
        m.hip[j]=m.pelvis+m.right*(sign*.106);
        Vec foot=p.pos+r*(sign*(.138+.048*low))+
            f*((1.-move)*sign*.079-.056*low)+travel*reach+
            Up*(.092+.151*swing+.092*rush*swing);
        if(!p.grounded) foot+=f*(.244*sign)+Up*(.217+.11*sign);
        const Vec crawl=m.hip[j]-f*(.762+.071*step*move)+r*(sign*(.171-.067*step*move))
            +Up*(.014+p.support.ankle[j]-p.support.hip);
        foot=MixPose(foot,crawl,flat);
        const auto delta=foot-m.hip[j];
        m.ankle[j]=m.hip[j]+Unit(delta)*std::min(.8745,delta.Length());
        const Vec pole=MixPose(f+sign*r*(.071+low*.27),r*(sign*.98)-Up*.245,flat);
        m.knee[j]=Bend(m.hip[j],m.ankle[j],pole,.445,.43);
        m.knee[j].z=std::max(m.knee[j].z,p.pos.z+.094+p.support.knee[j]);
        Vec toe=Unit(f+r*(sign*.166)-Up*(.211+.29*swing));
        m.toe[j]=m.ankle[j]+Unit(MixPose(toe,-Up*.85+r*(.263*sign)+f*.16,flat))*.157;
        m.toe[j].z=std::max(m.toe[j].z,p.pos.z+.034+p.support.ankle[j]);
        m.shoulder[j]=m.spine+m.right*(sign*.218);
        // Grip coordinates are relative to the receiver. Keep a palm under
        // the barrel or on the MP 40 magazine well, clear of the drum.
        constexpr Vec support[Players]={
            {.333,-.014,-.126},{.435,-.022,-.051},{.387,-.018,-.062},
            {.392,-.018,-.056},{.428,-.016,-.049},{.388,-.019,-.066}};
        const bool upright=slot==MP40||slot==MG34;
        const Vec grip=pistol?Vec{.132,.026*sign,-.086}:
            (j?(upright?Vec{.142,.02,-.107}:Vec{.129,.02,-.067}):support[slot]);
        Vec wrist=m.rifle+aim*grip.x+side*grip.y+normal*grip.z;
        if(!j && twoHands)
        {
            // Move the palm along the gun before straightening the elbow.
            const Vec stretch=wrist-m.shoulder[j];
            m.shoulder[j]+=Unit(stretch)*Clamp(stretch.Length()-.548,0.,.055);
            const Vec armSpan=wrist-m.shoulder[j];
            const double along=armSpan.Dot(aim);
            const double radial=std::sqrt(std::max(0.,.543*.543-armSpan.Sq()+along*along));
            wrist=wrist-aim*Clamp(along-radial,0.,slot==MP40?.034:.091);
        }
        if(j && bolt) wrist+=aim*(.076*handling)+side*(.069*handling)+normal*(.082*handling);
        if(!j) wrist=MixPose(wrist,m.pelvis+front*.231-up*.014,load);
        if(p.kit>=Bomb)
        {
            const double pull=p.throwing?Smooth(.04,.37,p.arm):0.;
            const Vec raised=m.shoulder[j]+f*(.383-(p.underhand?.322:.552)*pull)
                +Up*(-.149+(p.underhand?-.313:.489)*pull)-r*(.129-.31*pull);
            wrist=j?raised:m.shoulder[j]+f*.434+Up*(-.19+.221*pull)+r*.129;
        }
        if(p.Releasing())
        {
            const double t=ThrowFollow-p.arm;
            const double extension=Smooth(0.,.122,t);
            const Vec start=m.shoulder[j]+f*(p.underhand?.061:-.169)+Up*(p.underhand?-.462:.34)+r*.181;
            const Vec reachHand=m.shoulder[j]+f*.556+Up*(p.underhand?-.037:.113)-r*.086;
            const Vec gesture=j?MixPose(start,reachHand,extension):m.shoulder[j]+f*.382+r*.121-Up*.049;
            wrist=MixPose(gesture,wrist,Smooth(.156,ThrowFollow,t));
        }
        wrist=MixPose(wrist,m.spine+f*.271+up*.178+m.right*(sign*.179),clamber);
        wrist=MixPose(wrist,m.pelvis+up*.24+front*.245+m.right*(sign*.027),Smooth(.0,.23,p.aid));
        if(p.fastening)
        {
            const double sec=p.fastening*TickTime;
            const double tug=std::sin(sec*6.49+sign)*.041;
            const Vec knot=p.fixture+r*(sign*(.103+tug))+Up*(j?.068+tug:-.072);
            const Vec pack=m.pelvis+r*(sign*.084)+front*.21;
            wrist=MixPose(pack,knot,Smooth(.06,1.07,sec));
        }
        const auto shaft=wrist-m.shoulder[j];
        m.hand[j]=m.shoulder[j]+Unit(shaft)*std::min(.566,shaft.Length());
        m.elbow[j]=Bend(m.shoulder[j],m.hand[j],-Up*.947-f*.42+r*(sign*(.478+.367*flat)),.305,.264);
        m.elbow[j].z=std::max(m.elbow[j].z,p.pos.z+.081);
    }
    return m;
}
// Nearest positive entry into a segment capped at both ends. The same rig
// produces the visible sleeves, boots and head used in a rewound hit test.
bool TracePerson(Vec eye,Vec dir,const Skeleton& m,Strike& best)
{
    bool hit=false;
    const auto save=[&](double t,int id){
        if(t>.0001 && t<best.distance){best.distance=t;best.part=id;hit=true;}
    };
    auto sphere=[&](Vec center,double radius,int id)
    {
        const Vec d=eye-center;
        const double b=dir.Dot(d),h=b*b-d.Sq()+radius*radius;
        if(h>=0.) save(-b-std::sqrt(h),id);
    };
    auto limb=[&](Vec a,Vec b,double radius,int id)
    {
        const Vec v=b-a,w=eye-a;
        const double vv=v.Sq(),dd=v.Dot(dir),vw=v.Dot(w),dw=dir.Dot(w);
        const double m0=vv-dd*dd,m1=vv*dw-vw*dd,m2=(w.Sq()-radius*radius)*vv-vw*vw;
        const double h=m1*m1-m0*m2;
        if(m0>1.e-13 && h>=0.)
        {
            const double t=(-m1-std::sqrt(h))/m0;
            const double y=vw+t*dd;
            if(y>=0. && y<=vv)save(t,id);
        }
        sphere(a,radius,id);sphere(b,radius,id);
    };
    sphere(m.head,.137,Helmet);
    limb(m.neck,m.head,.092,Helmet);
    for(int s=0;s<2;++s)
    {
        const int n=s*SideCount;
        const Vec d=m.right*(s?.065:-.065);
        limb(m.pelvis+d,m.spine+d,.149,Tunic);
        limb(m.shoulder[s],m.elbow[s],.091,Sleeve+n);
        limb(m.elbow[s],m.hand[s],.072,Forearm+n);
        sphere(m.hand[s],.075,Hand+n);
        limb(m.hip[s],m.knee[s],.119,Thigh+n);
        limb(m.knee[s],m.ankle[s],.087,Shin+n);
        limb(m.ankle[s],m.toe[s],.079,Boot+n);
    }
    return hit;
}
}
