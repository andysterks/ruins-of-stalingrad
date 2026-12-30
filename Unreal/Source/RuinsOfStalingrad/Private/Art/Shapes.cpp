#include "Art/Form.h"
#include <cstring>

namespace Volga
{
void Mesh::Block(Vec c, Vec size, double cut, Color color, double yaw)
{
    const double x=size.x*.5,y=size.y*.5,z=size.z*.5;
    const double k=std::min(cut,std::min(y,z)*.88);
    const std::array<Vec,8> ring{{
        {0,-y+k,-z},{0,y-k,-z},{0,y,-z+k},{0,y,z-k},
        {0,y-k,z},{0,-y+k,z},{0,-y,z-k},{0,-y,-z+k}}};
    const Vec axis=Direction(yaw)*x;
    for (int i=0;i<8;++i)
    {
        const Vec a=c+RotateZ(ring[i],yaw), b=c+RotateZ(ring[(i+1)%8],yaw);
        Quad(a-axis,b-axis,b+axis,a+axis,(i%2)?Tint(color,1.09):color);
        Tri(c+axis,a+axis,b+axis,color);
        Tri(c-axis,b-axis,a-axis,Tint(color,.92));
    }
}

void Mesh::Stone(Vec c,Vec size,Color color,Random& rng,int sides)
{
    const int count=std::clamp(sides,3,12);
    std::array<Vec,12> base{}, top{};
    const double yaw=rng.Range(-Pi,Pi);
    const Vec tip={rng.Range(-.28,.28)*size.x,rng.Range(-.28,.28)*size.y,size.z};
    for (int i=0;i<count;++i)
    {
        const Vec u=Direction(yaw+(i+rng.Range(-.23,.23))*Pi*2./count)*rng.Range(.75,1.2);
        const Vec v={size.x*u.x,size.y*u.y,0};
        base[i]=c+v-Vec{0,0,size.z*.32};
        top[i]=c+v*rng.Range(.38,.83)+tip*rng.Range(.38,.83);
    }
    for (int i=0;i<count;++i)
    {
        const int j=(i+1)%count;
        const Color co=Tint(color,rng.Range(.91,1.05));
        Quad(base[i],base[j],top[j],top[i],co);
        Tri(c+tip,top[i],top[j],Tint(co,1.03));
    }
}
void Mesh::Hoop(Vec c, Vec axis,double radius,double thickness,Color color,int sides)
{
    const Vec z=Unit(axis);
    const Vec x=(std::abs(z.z)>.97)?Vec{1,0,0}:Unit(z.Right());
    const Vec y=Cross(z,x);
    const auto radial=[&](int i) { return x*std::cos(2.*Pi*i/sides)+y*std::sin(2.*Pi*i/sides); };
    for(int j=0;j<sides;++j)
        Tube(c+radial(j)*radius,c+radial(j+1)*radius,thickness,color,5,-1,false);
}

// Small geometric industrial stencil, in 5 by 7 cells. Symbols for Cyrillic signs
// are addressed by their drawing shape. The mesh uses no font or texture atlas.
void Mesh::Lettering(Vec base, Vec normal,const char* text,double h, Color color)
{
    const Vec x=Unit(normal).Right()*(-h/7.), z={0,0,h/7.};
    const int n=static_cast<int>(std::strlen(text));
    Vec p=base-x*((6*n-1)*.5);
    for (const char* s=text;*s;++s,p=p+x*6.)
    {
        std::array<int,7> a{};
        switch(*s)
        {
            case '0': a={14,17,17,17,17,17,14};break;
            case '1': a={4,12,4,4,4,4,14};break;
            case '2': a={14,17,1,6,8,16,31};break;
            case '3': a={30,1,1,14,1,1,30};break;
            case '4': a={2,6,10,18,31,2,2};break;
            case '5': a={31,16,16,30,1,1,30};break;
            case '6': a={14,16,16,30,17,17,14};break;
            case '7': a={31,1,2,4,8,8,8};break;
            case '8': a={14,17,17,14,17,17,14};break;
            case '9': a={14,17,17,15,1,1,14};break;
            case 'A': a={14,17,17,31,17,17,17};break;
            case 'B': a={30,17,17,30,17,17,30};break;
            case 'C': a={14,17,16,16,16,17,14};break;
            case 'D': a={14,10,10,10,10,31,17};break; // Д
            case 'E': a={31,16,16,30,16,16,31};break;
            case 'K': a={17,18,20,24,20,18,17};break;
            case 'M': a={17,27,21,21,17,17,17};break;
            case 'H': a={17,17,17,31,17,17,17};break;
            case 'O': a={14,17,17,17,17,17,14};break;
            case 'P': a={30,17,17,30,16,16,16};break;
            case 'T': a={31,4,4,4,4,4,4};break;
            case 'Y': a={17,17,17,15,1,2,28};break; // У
            case 'U': a={18,18,18,18,18,31,1};break; // Ц
            case 'X': a={17,17,10,4,10,17,17};break;
            case 'L': a={7,9,9,9,9,9,17};break; // Л
            case 'G': a={31,16,16,16,16,16,16};break; // Г
            case 'V': a={31,17,17,17,17,17,17};break; // П
            case '-': a={0,0,0,31,0,0,0};break;
            case '>': a={8,4,2,31,2,4,8};break;
            case '<': a={2,4,8,31,8,4,2};break;
        }
        for(int j=0;j<7;++j)
            for(int i=0;i<5;)
            {
                if(!(a[j]&(16>>i))) {++i;continue;}
                const int start=i;
                while(i<5 && (a[j]&(16>>i))) ++i;
                const Vec q=p+x*start+z*(6-j), r=q+x*(i-start);
                Quad(q,q+z,r+z,r,color);
            }
    }
}
}
