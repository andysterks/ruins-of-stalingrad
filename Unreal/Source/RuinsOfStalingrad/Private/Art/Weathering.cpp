#include "Art/Weathering.h"

namespace Volga
{
// Small meshes share the building material and its spatial batches. Each
// accent is inset from its neighbours to keep thin details stable at range.
void Weathering::Poster(Vec p,Vec out,double width,int motif)
{
    const Vec x=-out.Right()*width;
    const auto q=[&](double u,double v,double offset){return p+x*(u-.5)+Up*(v*width)+out*offset;};
    const Color stock=motif?0xc3a780:0xd3bf94;
    const Color print=motif?0x263b40:0x9f3528;
    auto rect=[&](double l,double t,double h,double b,double d,Color c)
    {
        m.Quad(q(l,b,d),q(l,t,d),q(h,t,d),q(h,b,d),c);
    };
    rect(0.,1.424,1.,.068,.006,stock);
    for(int j=0;j<9;++j)
        m.Tri(q(j/9.,.068,.006),q((j+1)/9.,.068,.006),q((j+.63)/9.,r.Range(0.,.052),.009),Tint(stock,.916));
    rect(.053,1.369,.947,.391,.012,print);
    m.Tri(q(.07,.436,.018),q(.15,1.3,.018),q(.924,1.242,.018),stock);
    if(!motif)
    {
        // Rising chimneys above a sawtooth roof.
        for(int i=0;i<3;++i)
        {
            const double a=.137+.213*i;
            rect(a,1.227-i*.116,a+.104,.504,.023,0x443936);
            rect(a-.011,1.211-i*.116,a+.114,1.17-i*.116,.028,0xb54026);
            m.Tri(q(a,.428,.034),q(a,.711,.034),q(a+.28,.428,.034),0x383537);
        }
    }
    else
    {
        // River steamer, cut as three blocks of ink.
        rect(.32,.891,.413,.582,.024,Brick);
        rect(.483,.793,.541,.573,.024,Brick);
        rect(.224,.628,.684,.494,.03,0xd9c69c);
        m.Quad(q(.259,.45,.037),q(.103,.551,.037),q(.827,.553,.037),q(.69,.45,.037),Tar);
        m.Lettering(q(.5,.166,.016),out,"BOLGA",width*.175,print);
    }
    if(!motif)for(int i=0;i<3;++i)rect(.066,.329-i*.083,i==2?.614:.892,.286-i*.083,.013,print);
}
void Weathering::Rainmark(Vec p,Vec normal,double width,double height,Color color,int count)
{
    const Vec x=normal.Right();
    for(int j=0;j<count;++j)
    {
        const Vec a=p+x*(r.Range(-.49,.49)*width)+normal*(.007+j*.0011);
        const Vec b=a-Up*(r.Range(.064,1.)*height)+x*r.Range(-.038,.038);
        const Vec d=x*(r.Range(.021,.452)*width/count);
        m.Quad(a-d,b-d*.123,b+d*.36,a+d,Tint(color,r.Range(.948,1.179)));
    }
}
void Weathering::Scab(Vec p,Vec normal,double rw,double rh,Color base)
{
    const Vec u=normal.Right()*rw,z=Up*rh;
    auto ray=[&](int index){return (u*std::cos(index*Pi/7.)+z*std::sin(index*Pi/7.))*r.Range(.69,1.226);};
    Vec a=ray(0);
    const Vec first=a;
    for(int j=0;j<14;++j)
    {
        const Vec b=j==13?first:ray(j+1);
        m.Tri(p+normal*.008,p+a,p+b,Tint(base,r.Range(.76,1.07)));
        const Vec bias=u*.106+z*.057+normal*.013;
        m.Tri(p+bias+a*.617,p+bias+b*.617,p+bias+normal*.013,Tint(base,.692));
        if(j==4||j==10)m.Tri(p+a,p+a*1.38,p+a*.86+b*.14,Tint(base,.867));
        a=b;
    }
}
void Weathering::Sheets(Vec p,double radius,int n,double weight)
{
    for(int j=0;j<n;++j)
    {
        const Vec pos=p+Direction(r.Unit()*Pi*2.)*(radius*r.Range(.19,1.))+Up*(.012+(j%7)*.0017);
        const Vec u=Direction(r.Range(-.33,2.72))*r.Range(.128,.248)*weight;
        const Vec v=u.Right()*1.267;
        const Color c=Mix(0x8f7762,Paper,r.Range(.09,.76));
        const Vec curl=Up*r.Range(.007,.103);
        m.Quad(pos-u-v,pos+u-v,pos+u+v*.641,pos-u+v*.641,c);
        m.Quad(pos-u+v*.641,pos+u+v*.641,pos+u+v+curl,pos-u+v+curl*.54,Tint(c,.867));
        if(j%4!=1)continue;
        for(int line=0;line<4;++line)
        {
            const auto a=pos-u*.78+v*(.391-.256*line)+Up*.0029;
            double length=line==0?1.54:r.Range(.5,1.327);
            m.Quad(a,a+u*length,a+u*length+v*.112,a+v*.112,Tint(c,.674));
        }
    }
}
void Weathering::Ash(Vec p,double radius,double shortAxis,double yaw,Color ground,bool small)
{
    const Vec l=Direction(yaw)*radius,d=l.Right()*shortAxis;
    const Vec c=p+Up*.009;
    auto point=[&](double angle){return l*std::cos(angle)+d*std::sin(angle);};
    Vec a=l;
    for(int j=0;j<15;++j)
    {
        const Vec b=j==14?l:point(2.*Pi*(j+1)/15.)*r.Range(.64,1.16);
        const Color ash=Tint(ground,r.Range(.874,1.097));
        m.Tri(c+Up*.002,c+a,c+b,ash);
        if(j%4) m.Tri(c+a,c+a*1.49,c+a*.41+b*.63,ash);
        a=b;
    }
    for(int j=0;j<(small?9:27);++j)
    {
        const Vec b=point(r.Unit()*Pi*2.)*r.Range(.315,1.677);
        auto col=Mix(ground,Brick,r.Range(.1,.7));
        const double size=r.Range(.06,.18)*(small?.72:1.);
        if(j%4==0)
            m.Box(c+b+Up*(size*.179),{size*1.93,size*.94,size*.502},col,b.Heading());
        else
        {
            Vec e=Direction(r.Unit()*Pi*2.)*size;
            m.Tri(c+b+Up*.026-e,c+b+e.Right()*.17,c+b+e.Right()+Up*.016,col);
        }
    }
}
void Weathering::Cloth(Vec origin,Vec normal,double width,double fall,Color c,int n)
{
    const auto x=normal.Right();
    const auto fold=[&](int j)
    {
        const double u=double(j)/n;
        return origin+x*(width*(u-.5))+normal*(.097*std::sin(u*Pi*4.51));
    };
    auto rag=[&](int j){return fold(j)-Up*(fall*(j%5==1?.49:r.Range(.68,1.)))+normal*.177+x*.086;};
    Vec foot=rag(0);
    for(int j=0;j<n;++j)
    {
        const auto end=rag(j+1);
        const auto a=fold(j),b=fold(j+1);
        m.Quad(a,foot,end,b,Tint(c,r.Range(.84,1.092)));
        m.Quad(a,b,end,foot,Tint(c,.83));
        foot=end;
    }
}
void Weathering::Shelter(int team)
{
    const auto base=Block(w.district).Home(team);
    const Vec dir=team?-East:East;
    const auto back=base-dir*3.018;
    // A duty board and route map face soldiers coming in from the street.
    const Vec p=back+Up*1.77;
    m.Box(p,{2.42,.122,1.49},Wood);
    m.Box(p+dir*.076,{2.28,.052,1.372},0x3d4037);
    const Vec origin=p+dir*.128;
    m.Box(origin,{1.464,.014,1.093},0xa28f6d);
    for(int i=-2;i<=2;++i)
    {
        const Vec a=origin+North*(i*.26)+dir*.015;
        m.Beam(a-Up*.436,a+Up*.424,.014,.012,0x726352);
        const Vec b=origin+Up*(i*.173)+dir*.018;
        m.Beam(b-North*.626,b+North*.61,.014,.015,0x665e54);
    }
    const Vec here=origin+dir*.043;
    m.Beam(here-North*.499-Up*.195,here+Up*.196,.046,.039,Brick);
    m.Beam(here+Up*.196,here+North*.565-Up*.074,.046,.039,Brick);
    for(double s:{-1.,1.})for(int j=0;j<3;++j)
        m.Box(origin+Vec{.936*s,.0,-.371+j*.38},{.241,.031,.276},j==1?Dust:Paper);
    Sheets(back+dir*.42,1.04,8,.66);
    for(double s:{-1.,1.})
    {
        const Vec a=base+North*(4.823*s)+dir*2.897;
        Rainmark(a+Up*2.78,-North*s,3.19,1.172,team?0x723f38:0x454e53);
    }
}
void Weathering::Dress()
{
    for(int team=0;team<2;++team)Shelter(team);
    switch(w.district)
    {
    case Tenements:Apartments();break;
    case Granary:Elevator();break;
    case Station:Terminus();break;
    case Landing:Quay();break;
    default:break;
    }
}
}
