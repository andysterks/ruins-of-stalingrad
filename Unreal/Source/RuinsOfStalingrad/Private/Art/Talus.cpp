#include "Art/Fracture.h"

namespace Volga::Breakage
{
namespace
{
// Deeper collapses spill across old walls. Sweep neighbouring deposits
// into one irregular bed. Use its actual triangles for both sight and feet.
constexpr int NX=138,NY=72;
constexpr double X0=-23.,Y0=-30.,Pitch=1./3.;
constexpr Vec Sample(int x,int y){return {X0+x*Pitch,Y0+y*Pitch,0.};}
struct Bed
{
    struct Node {double high=0.,total=0.,z=0.;};
    std::vector<Node> grid=std::vector<Node>((NX+1)*(NY+1));
    Node& At(int x,int y){return grid[x+(NX+1)*y];}
    double Z(int x,int y) const{return grid[x+(NX+1)*y].z;}
    Vec Point(int x,int y) const{return Sample(x,y)+Up*Z(x,y);}
    double Surface(Vec p) const
    {
        const auto u=Clamp((p.x-X0)/Pitch,0.,NX-.001),v=Clamp((p.y-Y0)/Pitch,0.,NY-.001);
        const int x=int(u),y=int(v);
        const auto a=Z(x,y),b=Z(x+1,y),c=Z(x+1,y+1),d=Z(x,y+1);
        return std::max(0.,(1.-(u-x))*((1.-(v-y))*a+(v-y)*d)+(u-x)*((1.-(v-y))*b+(v-y)*c));
    }
    void Deposit(Vec center,Vec axis,double radius,double width,double rise)
    {
        const double arc=std::max(width,radius);
        const int x0=std::max(0,int((center.x-X0-arc)/Pitch)),x1=std::min(NX,int((center.x-X0+arc)/Pitch));
        const int y0=std::max(0,int((center.y-Y0-arc)/Pitch)),y1=std::min(NY,int((center.y-Y0+arc)/Pitch));
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)
        {
            const auto gap=Sample(x,y)-center;
            const double r2=Square(gap.Dot(axis)/radius)+Square(gap.Dot(axis.Right())/width);
            if(r2>=1.)continue;
            const double z=rise*Square(1.-r2);
            auto& v=At(x,y);
            v.total+=z;
            v.high=std::max(v.high,z);
        }
    }
    void Spill(const State& damage,int n,Row row)
    {
        Random dice{(damage.seed*0xe835b9f9u+uint32_t(Id(n,Deck,row))*0x18f354d1u)^0xe27a153du};
        dice.Unit();
        const double outward=Outward(row);
        const bool hall=row==Hall;
        const auto y=hall?Center(Hall):Center(row)-outward*dice.Range(.16,2.38);
        const auto off=Vec{Width*n+dice.Range(-1.28,1.28),y,0.};
        const auto along=Direction(dice.Range(0.,Pi));
        const double length=dice.Range(4.33,5.86),width=dice.Range(3.16,4.87);
        const auto peak=dice.Range(1.03,2.17);
        Deposit(off,along,length,width,hall?peak*.76:peak);
        // Leaning wall fans and a secondary crest of broken floor joists.
        const auto fall=Direction(Pi*.5*outward+dice.Range(-.89,.89));
        const auto fan=off+fall*dice.Range(1.42,3.33);
        Deposit(fan,fall,3.52,hall?2.13:2.67,hall?.57:1.01);
        const auto shoulder=off-along*dice.Range(1.2,2.69);
        Deposit(shoulder,fall,2.67,2.07,dice.Range(.78,1.6));
        if(row==Rear && std::abs(n)==RadiusInBays)
            Deposit({Width*n,-25.6,0.},fall,3.63,2.46,.89);
    }
    void Settle(const State& damage)
    {
        const double phase=(damage.seed%857)*.034;
        Random dice{damage.seed^0x47f56d85u};
        for(int y=0;y<=NY;++y)for(int x=0;x<=NX;++x)
        {
            auto& v=At(x,y);
            const auto p=Sample(x,y);
            const double texture=.136*std::sin(.73*p.x+1.15*p.y+phase)+.071*std::cos(1.77*p.x-.76*p.y)
                +.058*std::sin(p.x*3.32+2.93*p.y)+dice.Range(-.068,.068);
            double z=v.high+.36*(v.total-v.high);
            // Compress the crest and feather the apron into the pavement.
            z=z>1.19?1.19+.72*(1.-std::exp(-(z-1.19)*1.13)):z;
            z+=texture*Smooth(.04,.85,z);
            const double edge=std::min({x,y,NX-x,NY-y})*Pitch;
            z=std::min({z,2.018,edge*.55});
            if(std::abs(p.x)<18.93 && p.y>=Back-.23 && p.y<Face+.27 &&
                !damage.Gone(Nearest(p.x),Deck,RowAt(p.y)))
                z=std::min(z,RowAt(p.y)==Hall?.08:.53);
            v.z=z-.046;
        }
        // Cap local slopes in both directions, leaving the larger crests
        // intact. An ordinary walking step must be enough, even diagonally.
        for(int pass:{1,-1})for(int j=0;j<=NY;++j)for(int i=0;i<=NX;++i)
        {
            const int x=pass>0?i:NX-i,y=pass>0?j:NY-j;
            auto& z=At(x,y).z;
            if(i)z=std::min(z,Z(x-pass,y)+.208);
            if(j)
            {
                z=std::min(z,Z(x,y-pass)+.208);
                if(i)z=std::min(z,Z(x-pass,y-pass)+.281);
                if(i<NX)z=std::min(z,Z(x+pass,y-pass)+.281);
            }
        }
    }
    void Shell(Fabric& out,House house,uint32_t seed) const
    {
        const auto clay=house==West17?0x865948:0x8c6e53;
        for(int y=0;y<NY;++y)for(int x=0;x<NX;++x)
        {
            const auto a=Point(x,y),b=Point(x+1,y),c=Point(x+1,y+1),d=Point(x,y+1);
            if(std::max({a.z,b.z,c.z,d.z})<=0.)continue;
            Random grain{(seed^uint32_t(y*NX+x)*0xd87135abu)|1u};
            const double brightness=.34+.13*std::cos(a.x*1.47-a.y*.91)+.09*std::sin(a.y*2.1+a.x*.74);
            const auto earth=Mix(0x49403e,clay,brightness+.16*a.z);
            const auto add=[&](Vec p,Vec q,Vec r){
                out.main.Tri(p,q,r,Tint(earth,grain.Range(.86,1.14)));
                out.solid.Tri(p,q,r,FillToGrade);
            };
            if(grain.Unit()<.5){add(a,b,c);add(a,c,d);}
            else {add(a,b,d);add(b,c,d);}
        }
    }
};

// Place fragments on the slope at their real pitch. Only shallow relief
// sits above the walking mesh. Large broken pieces are half buried.
struct Scatter
{
    const Bed& bed;
    Mesh& mesh;
    Color brick,render;

    Vec On(Vec p,double lift=0.) const
    {
        p.z=bed.Surface(p)+lift;
        return p;
    }
    Color Stone(Random& r) const
    {
        const double pick=r.Unit();
        const auto base=pick<.42?brick:pick<.63?0x68615d:pick<.77?render:pick<.91?0x51433e:0x9e8571;
        return Tint(base,r.Range(.66,1.17));
    }
    void Patch(Vec p,Random& r) const
    {
        // A torn section of brickwork still in bond, with an irregular
        // missing corner. Individual courses hang together on the mortar.
        const auto u=Direction(r.Range(-Pi,Pi)),v=u.Right();
        const double w=r.Range(.28,.425);
        const int rows=3+int(r.Unit()*5),cols=3+int(r.Unit()*5);
        const double pitch=r.Range(-.11,.11);
        const auto a=On(p-u*.63),b=On(p+u*.63),c=On(p-v*.63),d=On(p+v*.63);
        const auto x=u+Up*((b.z-a.z)/1.26+pitch),y=v+Up*((d.z-c.z)/1.26-pitch*.49);
        const auto start=On(p,.031)-x*(.5*cols*w)-y*(.5*rows*.188);
        const auto pigment=Tint(brick,r.Range(.75,1.28));
        for(int j=0;j<rows;++j)
        {
            const int count=cols-int(r.Unit()*1.27)-std::max(0,j-rows+3);
            const auto first=start+y*(j*.188)+x*((j%2)*w*.45);
            for(int i=0;i<count;++i)
            {
                const Vec mid=first+x*(w*(i+.5))+Up*r.Range(-.019,.019);
                if(mid.z>2.18 || mid.z<.02 || mid.z-bed.Surface(mid)>.208)continue;
                const auto edge=x*((w-.012)*.5);
                mesh.Beam(mid-edge,mid+edge,.178,.221,Tint(pigment,r.Range(.86,1.16)));
                if(r.Unit()<.26)
                    mesh.Beam(mid-edge*.94+Up*.117,mid+edge*.94+Up*.117,.164,.028,Tint(render,r.Range(.73,1.)));
            }
        }
    }
    void Plate(Vec p,Random& r) const
    {
        // Jagged, thick floor fragments with fractured edges, exposed
        // aggregate and occasional curled lengths of reinforcement.
        const auto u=Direction(r.Range(-Pi,Pi)),v=u.Right();
        const double reach=r.Range(.62,1.68),span=r.Range(.46,1.04);
        const auto x=On(p+u*.79)-On(p-u*.79),y=On(p+v*.61)-On(p-v*.61);
        const auto slope=u+Up*(x.z/1.58+r.Range(-.124,.124));
        const auto cross=v+Up*(y.z/1.22+r.Range(-.13,.13));
        const double size=r.Range(.193,.313);
        const auto slab=Tint(r.Unit()<.37?render:0x867d73,r.Range(.72,1.085));
        const Vec center=On(p,r.Range(.051,.14));
        constexpr int corners=7;
        Vec ring[corners];
        for(int i=0;i<corners;++i)
        {
            const double theta=(i+r.Range(-.19,.19))*2.*Pi/corners;
            const double dx=reach*std::cos(theta)*r.Range(.78,1.19);
            const double dy=span*std::sin(theta)*r.Range(.79,1.18);
            auto q=center+slope*dx+cross*dy;
            q.z=std::min({q.z+r.Range(-.042,.043),bed.Surface(q)+.31,2.26});
            ring[i]=q;
        }
        for(int i=0;i<corners;++i)
        {
            const auto a=ring[i],b=ring[(i+1)%corners];
            mesh.Tri(center,a,b,Tint(slab,r.Range(.9,1.05)));
            mesh.Quad(a-Up*size,b-Up*size,b,a,Tint(slab,r.Range(.52,.72)));
            if(i!=0 || r.Unit()<.52)continue;
            const auto wire=Unit((a+b)*.5-center);
            for(int k=0;k<3;++k)
            {
                const auto from=a+(b-a)*(.19+k*.31)-Up*(size*.43);
                if(from.z<bed.Surface(from))continue;
                const auto tip=from+wire*r.Range(.24,.54);
                mesh.Tube(from,tip,.016,0x654738,5);
                mesh.Tube(tip,tip+wire*.13-Up*.135,.016,Iron,5);
            }
        }
    }
    void Timber(Vec p,Random& r) const
    {
        const auto u=Direction(r.Range(-Pi,Pi));
        const bool iron=r.Unit()<.22;
        const auto w=r.Range(.086,.214),l=r.Range(.73,2.12);
        const auto col=iron?0x403d39:r.Unit()<.6?0x574035:0x372f2b;
        const int count=iron?1:(r.Unit()<.57?1:2);
        for(int k=0;k<count;++k)
        {
            const auto offset=u.Right()*k*r.Range(.17,.38);
            const auto a=On(p+offset-u*l,r.Range(-.19,.085));
            const auto split=u.Right()*k*r.Range(-.24,.2);
            const auto b=On(p+offset+u*l+split,r.Range(-.04,.142));
            if(a.z<.01 && b.z<.01)continue;
            const auto f=Unit(b-a);
            mesh.Beam(a,b,w,w*.91,Tint(col,r.Range(.74,1.17)));
            if(iron)
            {
                for(double side:{-.5,.5})
                    mesh.Beam(a+Up*(w*side),b+Up*(w*side),w*1.42,w*.19,0x534d43);
            }
            else
            {
                const auto end=b+f*.096;
                mesh.Beam(b-f*.038,end,w*.84,w*.8,0x85634b);
                mesh.Beam(end-f*.04,end+f*.162+u.Right()*.034,w*.3,w*.29,0x967052);
                if(k==1)mesh.Beam(a+Up*.085,a+(b-a)*.64+Up*.085,w*.44,w*.18,Wood);
            }
        }
    }
    void Dress(const State& damage) const
    {
        // Keep a stable local pattern as adjacent bays join. Scatter by
        // patch of earth, independently of the building's bay spacing.
        for(int j=2;j<NY-2;j+=3)for(int i=2;i<NX-2;i+=3)
        {
            const auto id=uint32_t(i*NY+j);
            Random r{(damage.seed*0xa91cd37fu+id*0x47273b7du)|1u};
            r.Unit();
            const Vec p=Sample(i,j)+Vec{r.Range(-.53,.53),r.Range(-.53,.53),0.};
            const double z=bed.Surface(p);
            const double apron=std::max({bed.Z(i-2,j),bed.Z(i+2,j),bed.Z(i,j-2),bed.Z(i,j+2)});
            if(z<.007 && apron<.025)continue;
            const double relic=r.Unit();
            if(z>.41 && z<1.89)
            {
                if(relic<.062)Plate(p,r);
                else if(relic<.132)Patch(p,r);
                else if(relic<.209)Timber(p,r);
            }
            const int count=int(r.Range(3.,14.)*(z>.19?1.:.67));
            for(int k=0;k<count;++k)
            {
                const auto q=p+Vec{r.Range(-.71,.71),r.Range(-.71,.71),0.};
                const auto ground=On(q);
                const auto col=Stone(r);
                const double s=r.Range(.053,.224)*(ground.z<.17?.61:1.);
                if(k%4==0)
                    mesh.Stone(ground,{1.36*s,.98*s,.79*s},col,r,4);
                else
                {
                    const auto axis=Direction(r.Range(-Pi,Pi));
                    const double half=s*r.Range(.84,1.42);
                    const auto a=On(q-axis*half,r.Range(-.055,.054));
                    const auto b=On(q+axis*half,r.Range(-.053,.073));
                    mesh.Beam(a,b,.98*s,.77*s,col);
                }
            }
        }
    }
};
}

void FallenMasonry(Fabric& out,House h,const State& damage)
{
    Bed bed;
    bool any=false;
    for(auto row:Rows)for(int n=-RadiusInBays;n<=RadiusInBays;++n)
    {
        if(!damage.Gone(n,Deck,row))continue;
        bed.Spill(damage,n,row);
        any=true;
    }
    if(!any)return;
    bed.Settle(damage);
    bed.Shell(out,h,damage.seed);
    const auto clay=h==West17?0x934e39u:0x88553cu;
    const auto plaster=h==West17?0xb2997du:0xbe945du;
    Scatter{bed,out.main,clay,plaster}.Dress(damage);
}
}
