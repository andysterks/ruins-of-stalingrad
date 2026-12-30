#include "Art/Works.h"
#include "Art/FigureKit.h"

namespace Volga
{
namespace
{
struct Ring { double x, z, depth, width; };
void Tailor(Mesh& m, Vec p, std::initializer_list<Ring> rings, Color shade, int sides=8, bool seams=false)
{
    const auto point=[&](Ring r,int i)
    {
        const double a=2.*Pi*(i+.5)/sides;
        return p+Vec{r.x+r.depth*std::cos(a),r.width*std::sin(a),r.z};
    };
    const Ring* prev=nullptr;
    int level=0;
    for(const Ring& ring:rings)
    {
        for(int i=0;i<sides;++i)
        {
            const Vec c=point(ring,i+1),d=point(ring,i);
            if(!prev) m.Tri(p+Vec{ring.x,0,ring.z},c,d,Tint(shade,.78));
            else
            {
                const Vec a=point(*prev,i), b=point(*prev,i+1);
                if (seams)
                {
                    m.Tri(a,b,c,Tint(shade,1.+.044*std::sin(i*3+level)));
                    m.Tri(a,c,d,Tint(shade,1.-.039*std::cos(i*3+level*2)));
                }
                else m.Quad(a,b,c,d,shade);
            }
        }
        prev=&ring;
        ++level;
    }
    if(prev) for(int i=0;i<sides;++i)
        m.Tri(p+Vec{prev->x,0,prev->z},point(*prev,i),point(*prev,i+1),shade);
}

void Face(Mesh& m,bool olive)
{
    const Color skin=olive?0xc38961:0xba805c, shade=Tint(skin,.82),dark=0x48342a;
    Tailor(m,{0.,0.,0.},{{.029,1.538,.063,.062},{.047,1.576,.087,.079},
        {.037,1.648,.104,.093},{.024,1.715,.108,.091},{.017,1.785,.073,.069}},skin,10);
    for(double s:{-1.,1.})
    {
        m.Ellipsoid({.017,s*.087,1.624},{.025,.016,.035},shade,6,3);
        m.Beam({.135,s*.011,1.667},{.121,s*.057,1.673},.009,.009,dark);
        m.Beam({.135,s*.019,1.656},{.128,s*.047,1.658},.0056,.006,0x533629);
        m.Box({.134,s*.032,1.656},{.006,.007,.008},0x2c2723);
        m.Beam({.061,.084*s,1.669},{.086,.069*s,1.564},.012,.011,0x493d34);
        m.Beam({.086,.069*s,1.564},{.091,.026*s,1.539},.011,.011,0x493d34);
    }
    m.Tube({.133,0.,1.661},{.147,0.,1.616},.0077,Tint(skin,1.05),5,.015);
    m.Beam({.136,-.024,1.593},{.136,.024,1.593},.006,.0048,0x75402f);
    m.Beam({.135,-.015,1.586},{.135,.015,1.586},.005,.004,shade);
    const auto helmet=olive?0x726838:0x41494b;
    Tailor(m,{0.,0.,0.},{{.019,1.703,.156,.124},{.02,1.742,.134,.117},
        {.015,1.798,.107,.099},{.015,1.828,.058,.061}},helmet,olive?9:10);
    for(int i=0;i<10;++i)
    {
        const auto rim=[&](int j,bool lower)
        {
            const double a=Pi*.2*(j+.5),f=std::cos(a);
            const double drop=Clamp((.78-f)*1.27);
            return Vec{.019+f*(lower?.169:.156),std::sin(a)*(lower?.139:.124),
                lower?1.696-drop*(olive?.044:.067):1.704};
        };
        const Vec a=rim(i,true),b=rim(i+1,true),c=rim(i+1,false),d=rim(i,false);
        m.Quad(a,b,c,d,Tint(helmet,.96));
        m.Quad(d,c,b,a,Tint(helmet,.53));
        m.Beam(a,b,.0055,.006,Tint(helmet,.77));
    }
    if (!olive) for(double s:{-1.,1.})
        m.Tube({.032,.101*s,1.751},{.032,.121*s,1.751},.009,Metal,6);
}
Mesh Soldier(bool olive,bool torsoOnly=false)
{
    Mesh m;
    const Color cloth=olive?0x9e7b42:0x525e5c, trim=Tint(cloth,.8), belt=0x563b2b;
    const Color hide=0xbd8259;
    const Color trousers=olive?0x806337:0x444d4f, boots=0x342f2c;
    if(!torsoOnly) for(double s:{-1.,1.})
    {
        const Vec foot={s*.067,s*.139,.0};
        Mesh boot;
        boot.Block({.049,0,.036},{.281,.123,.054},.017,0x221f22);
        boot.Block({.071,0,.081},{.244,.128,.085},.027,boots);
        Tailor(boot,{},{{0,.05,.094,.067},{0,.142,.068,.061},{.007,.269,.082,.068},{.013,.38,.094,.083}},boots,7,true);
        m.Append(boot,foot,s*.146);
        const Vec knee={foot.x*.76+.035,s*.123,.531};
        m.Tube(foot+Up*.322,knee,.072,trousers,7,.099);
        m.Ellipsoid(knee-Vec{0,0,.068},{.112,.105,.117},trousers,7,4);
        m.Tube(knee,{.0,s*.106,.899},.099,trousers,7,.14);
        m.Ellipsoid({.02+foot.x*.47,s*.123,.718},{.132,.123,.213},trousers,7,4);
    }
    Tailor(m,{},{{-.017,.803,.154,.229},{0.,1.004,.133,.196},{.004,1.201,.154,.212},
        {.0,1.344,.158,.235},{.0,1.419,.131,.242},{.0,1.47,.098,.139}},cloth,8,true);
    Tailor(m,{},{{0,1.005,.146,.207},{0,1.079,.146,.209}},belt);
    m.Box({.14,0.,1.044},{.018,.086,.054},olive?0xb3986b:Metal);
    m.Box({.152,0.,1.044},{.01,.053,.033},olive?belt:0x64615a);
    m.Tube({.0,0,1.438},{.031,0,1.594},.071,hide,8);
    Tailor(m,{},{{.011,1.436,.109,.131},{.017,1.517,.088,.098}},trim,8);
    for(double s:{-1.,1.})
    {
        m.Tri({.098,0.,1.473},{.093,.098*s,1.489},{.136,.073*s,1.379},trim);
        m.Tri({.136,.073*s,1.379},{.093,.098*s,1.489},{.098,0.,1.473},trim);
        m.Block({.128,.089*s,1.27},{.044,.116,.135},.012,cloth);
        m.Box({.154,.089*s,1.32},{.011,.119,.037},Tint(cloth,1.084));
        m.Tube({.155,.089*s,1.316},{.167,.089*s,1.316},.009,0xb9a380,6);
        m.Block({.118,s*.116,.945},{.094,.139,.15},.026,belt);
        m.Box({.163,s*.116,.985},{.025,.139,.043},0x6b4936);
        m.Beam({.01,s*.106,1.457},{.14,s*.118,1.047},.038,.023,belt);
        m.Beam({.01,s*.106,1.457},{-.166,s*.136,1.271},.046,.031,belt);
        if(torsoOnly) continue;
        const Vec shoulder={.006,s*.218,1.362}, elbow={-.003,s*.303,1.084};
        const bool bend=(s>0.)==olive;
        const Vec wrist=bend?Vec{.217,s*.142,1.192}:Vec{.079,s*.273,.814};
        const Vec f=Unit(wrist-elbow);
        m.Ellipsoid(shoulder,{.097,.091,.105},cloth,7,4);
        m.Tube(shoulder,elbow,.094,cloth,7,.076);
        m.Ellipsoid(elbow,{.085,.088,.087},trim,7,4);
        m.Tube(elbow,wrist,.085,cloth,7,.057);
        m.Tube(wrist-f*.061,wrist,.065,trim,7,.061);
        m.Ellipsoid(wrist+f*.057,{.054,.041,.081},hide,7,4);
        m.Tube(wrist+North*.032,wrist+f*.064+North*.061,.021,hide,6,.016);
    }
    if(olive)
    {
        m.Ellipsoid({-.21,0,1.183},{.145,.193,.199},0x896537,7,4);
        m.Tube({-.207,.014,1.28},{-.234,0,1.446},.089,cloth,7,.056);
        m.Tube({-.232,0,1.346},{-.238,0,1.367},.083,trim,7);
        // A tied greatcoat sits inside the pivot of the shoulder and bends
        // around the front of the chest so the supporting arm swings clear.
        const Vec bottom={.116,.211,.913}, chest={.174,.001,1.209}, shoulder={.078,-.145,1.466};
        m.Tube(bottom,chest,.061,0x6a5042,9,.064);
        m.Tube(chest,shoulder,.064,0x715646,9,.057);
        m.Tube(shoulder,{-.197,-.175,1.414},.057,0x705445,9,.062);
        for(auto p:{bottom,chest,shoulder})m.Ellipsoid(p,{.066,.062,.061},0x6b5242,9,4);
        const auto bind=[&](Vec a,Vec b,double t)
        {
            Vec center=a+(b-a)*t,d=Unit(b-a);
            m.Tube(center-d*.016,center+d*.016,.067,0x3d2c20,9);
            m.Tube(center+d*.009,center+d*.014,.068,0x866149,9);
        };
        bind(bottom,chest,.085);bind(bottom,chest,.678);bind(chest,shoulder,.702);
    }
    else
    {
        m.Block({-.195,0,1.242},{.145,.288,.248},.038,0x80643f);
        m.Block({-.234,0,1.301},{.117,.3,.141},.027,0x94764c);
        m.Box({-.303,0,1.242},{.022,.047,.231},belt);
        const Vec a={-.177,.145,.824},b={-.163,.199,1.111};
        m.Tube(a,b,.071,0x666647,8);
        m.Tube(b-Up*.044,b,.081,0x51513a,8);
        m.Block({-.17,-.11,.91},{.131,.207,.199},.03,0x9e774b);
    }
    if(!torsoOnly) Face(m,olive);
    return m;
}
}
FigureKit TailorUniform(bool olive)
{
    FigureKit parts;
    auto& jacket=parts[Tunic];
    jacket=Soldier(olive,true);
    for(auto& v:jacket.vertices) v.z-=.92f;
    Face(parts[Helmet],olive);
    for(auto& v:parts[Helmet].vertices) {v.x-=.015f; v.z-=1.51f;}
    parts[LongGun]=Rifle(false);

    const Color cloth=olive?0x9e7b42:0x525e5c, trim=Tint(cloth,.8);
    const Color wool=olive?0x806337:0x444d4f, boots=0x342f2c, leather=0x493426;
    const Color hide=olive?0xc38961:0xba805c;
    if(olive)
    {
        // Flap, drawstring, strap ends and mess tin on the canvas knapsack.
        jacket.Block({-.305,0,.28},{.086,.249,.185},.032,0x856038);
        jacket.Block({-.332,0,.319},{.055,.253,.089},.016,0x96744c);
        for(double s:{-1.,1.})
        {
            jacket.Beam({-.266,s*.075,.4},{-.364,s*.075,.34},.024,.014,leather);
            jacket.Beam({-.364,s*.075,.34},{-.353,s*.075,.208},.024,.015,leather);
            jacket.Box({-.361,s*.075,.253},{.012,.035,.026},0x997c51);
            jacket.Beam({-.135,s*.15,.384},{-.28,s*.09,.401},.03,.018,leather);
        }
        jacket.Tube({-.191,.162,.045},{-.191,.162,.195},.077,0x696341,9,.086);
        jacket.Tube({-.191,.162,.175},{-.191,.162,.2},.091,0x625e4c,9);
        jacket.Beam({-.103,.16,.135},{-.269,.16,.135},.158,.021,leather);
    }
    // Upper and lower bones extend down their local -Z. Overlap the joints
    // slightly so the cloth still meets at full knee and elbow flexion.
    for(int i=0;i<2;++i)
    {
        const double s=i?1.:-1.;
        const int j=i*SideCount;
        auto& thigh=parts[j+Thigh];
        Tailor(thigh,{},{{0,-.463,.085,.081},{.014,-.401,.102,.094},
            {.005,-.257,.121,.112},{0,-.11,.136,.124},{0,.038,.111,.098}},wool,8,true);
        thigh.Ellipsoid({.004,0.,-.42},{.096,.091,.101},wool,8,4);
        auto& shin=parts[j+Shin];
        Tailor(shin,{},{{0,-.186,.076,.074},{-.012,-.122,.109,.101},
            {0,-.053,.091,.086},{0,.041,.08,.073}},wool,8,true);
        Tailor(shin,{},{{0,-.407,.071,.061},{.002,-.36,.073,.064},
            {0,-.27,.084,.072},{0,-.141,.095,.081}},boots,8,true);
        shin.Tube({0,0,-.168},{0,0,-.138},.093,Tint(boots,1.19),8,.096);
        shin.Tube({0,0,-.38},{0,0,-.349},.074,Tint(boots,1.12),8,.076);
        auto& boot=parts[j+Boot];
        boot.Block({.049,0,-.063},{.281,.123,.041},.016,0x211e1b);
        boot.Block({.063,0,-.021},{.251,.124,.072},.024,boots);
        boot.Ellipsoid({-.001,0,.003},{.085,.071,.078},boots,8,4);
        boot.Block({-.031,0,-.076},{.116,.115,.023},.009,0x292222);
        auto& sleeve=parts[j+Sleeve];
        sleeve.Ellipsoid({0,0,0},{.098,.091,.1},cloth,8,5);
        Tailor(sleeve,{},{{0,-.327,.074,.074},{0,-.245,.081,.082},
            {0,-.123,.088,.088},{0,.013,.099,.094}},cloth,8,true);
        sleeve.Ellipsoid({0,0,-.295},{.082,.085,.083},trim,7,4);
        auto& arm=parts[j+Forearm];
        Tailor(arm,{},{{0,-.264,.057,.054},{0,-.201,.073,.067},
            {0,-.159,.067,.068},{0,-.069,.086,.081},{0,.026,.074,.073}},cloth,8,true);
        arm.Tube({0,0,-.262},{0,0,-.211},.058,trim,8,.071);
        arm.Tube({0,0,-.253},{0,0,-.246},.061,Tint(cloth,1.05),8,.063);
        auto& hand=parts[j+Hand];
        hand.Ellipsoid({-.009,s*.015,0.},{.063,.043,.049},hide,8,4);
        for(int k=0;k<4;++k)
        {
            const double x=.036-.021*k;
            hand.Tube({x,s*.024,-.022},{x,-s*.036,-.018},.015,hide,6,.014);
            hand.Tube({x,-s*.036,-.018},{x+.004,-s*.036,.017},.014,Tint(hide,.94),6,.012);
        }
        hand.Tube({-.033,s*.034,.014},{.017,s*.028,.051},.021,hide,7,.016);
    }
    return parts;
}

void Works::BuildPeople()
{
    // Low-detail uniform studies, off the path and removable with P.
    // Thin metal footplates make clear they are scale references.
    for (double s:{-1.,1.})
    {
        const Vec p={-1.47,-10.9+s*.735,.012};
        people.Tube(p,p+Up*.04,.443,Iron,10);
        people.Tube(p+Up*.036,p+Up*.049,.434,0x7b715d,10);
        people.Append(Soldier(s>0.),p+Up*.049,Pi+s*.29,s>0.?.968:1.);
    }
}
}
