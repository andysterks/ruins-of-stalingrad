#include "Desk/Print.h"
#include "GameFramework/GameUserSettings.h"

namespace Dispatch
{
using namespace Paper;

void FPrint::Logotype(float x,float y,float size)
{
    // A cut stencil drawn at the display resolution. Both breaks in the
    // enclosed letters and the exposed paper are part of the wordmark.
    Type(TEXT("RUINS OF"),x-2*size,y,38*size,Brass,Caps);
    const float k=size*4.13f;
    y+=48*size;
    Rect(x+197*size,y-24*size,377*size,2*size,Brass,.85f);
    const auto bar=[&](float a,float b,float w,float h){Rect(x+a*k,y+b*k,w*k,h*k,Ivory);};
    const auto beam=[&](float a,float b,float c,float d,float w)
    {
        Stroke(x+a*k,y+b*k,x+c*k,y+d*k,Ivory,w*k);
    };
    for(TCHAR c:FString(TEXT("STALINGRAD")))
    {
        switch(c)
        {
        case 'S':
            bar(1,0,10,3.25f);bar(0,1,3.64f,8.4f);bar(8.36f,1,3.64f,4.7f);
            bar(1,8.4f,10,3.23f);bar(8.36f,10,3.64f,9);bar(0,14.1f,3.64f,4.9f);bar(1,16.75f,10,3.25f);
            break;
        case 'T':bar(0,0,12,3.25f);bar(4.1f,3.83f,3.8f,16.17f);break;
        case 'A':
            beam(1.84f,19.77f,4.76f,.28f,3.66f);beam(10.16f,19.77f,7.24f,.28f,3.66f);
            bar(3.31f,0,5.35f,1.85f);bar(2.85f,12.9f,6.05f,3.1f);break;
        case 'L':bar(0,0,3.8f,20);bar(3.72f,16.67f,7.42f,3.33f);break;
        case 'I':bar(0,0,3.8f,20);x-=8.2f*k;break;
        case 'N':bar(0,0,3.38f,20);bar(8.67f,0,3.35f,20);beam(1.88f,.65f,10.1f,19.34f,3.14f);break;
        case 'G':
            bar(1,0,10,3.25f);bar(0,1,3.73f,18);bar(8.36f,1,3.64f,4.8f);
            bar(5.78f,9,6.22f,3);bar(8.36f,11,3.64f,8);bar(1,16.75f,10,3.25f);break;
        case 'R':
            bar(0,0,3.71f,20);bar(4.29f,0,6.71f,3.25f);bar(8.36f,1,3.64f,9);
            bar(4.29f,8.13f,6.71f,3.14f);beam(6.38f,10.1f,10.36f,19.42f,3.61f);break;
        case 'D':
            bar(0,0,3.74f,20);bar(4.37f,0,6.06f,3.25f);bar(4.37f,16.75f,6.06f,3.25f);
            bar(8.23f,1.45f,3.77f,17.1f);break;
        default:break;
        }
        x+=14.93f*k;
    }
}
void FPrint::Brush(bool wide)
{
    const float span=X+(wide?844:633);
    Rect(0,0,W,H,0x091215,.133f);
    FadeRect(0,0,span,H,0x061013,.974f,wide?.879f:.75f);
    FadeRect(span,0,FMath::Max(238.f,W*.18f),H,0x061013,wide?.879f:.75f,0.f);
    FadeRect(0,0,W,135,Ink,.58f,.0f,true);
    FadeRect(0,H-212,W,212,Ink,0.f,.925f,true);
    const float l=X+67,r=W-X-67;
    Rect(l,Y+53,5,20,Brass);
    Type(TEXT("OCTOBER 1942     /     VOLGA FRONT"),l+18,Y+54,17,Ivory,Label);
    Type(TEXT("FIELD TEST    /    0.5.0"),r,Y+54,17,Ivory,Label,1.f,302,1.f,true);
    if(G.Page==EPage::Front||G.Page==EPage::Join||G.Page==EPage::Host)
    {
        const float left=r-565.f,top=Y+38;
        const bool over=Press(left,top,253,48,EAction::Name);
        Rect(left,top,253,48,over?Bar:Base,.93f);
        Edge(left,top,253,48,over?Brass:Border,1.f);
        Type(TEXT("[F2]"),left+15,top+15,17,Brass,Mono);
        Type(G.Preferences.Tag.IsEmpty()?TEXT("Set call sign"):G.Preferences.Tag,left+68,top+12,21,Ivory,Bold,0,176);
    }
    Rect(l,Y+94,r-l,1,Ivory,.22f);
}
void FPrint::Front()
{
    const float x=X+73,y=Y+139;
    Logotype(x,y,1.12f);
    Type(TEXT("Recover the dispatches or hold a house to the last bell."),x,y+170,24,Silver,Regular,0,650);
    const float first=y+224;
    const TCHAR* labels[]={TEXT("Dispatch vs bots"),TEXT("Host a private match"),TEXT("Join with code"),TEXT("Firing range"),TEXT("Twin Houses vs bots")};
    const EAction ids[]={EAction::Solo,EAction::Private,EAction::Join,EAction::Range,EAction::Houses};
    const TCHAR* tips[]={TEXT("OFFLINE"),TEXT("BOTH MODES"),TEXT("ONLINE"),TEXT("PRACTICE"),TEXT("OFFLINE")};
    const float w=517.f;
    for(int i=0;i<UE_ARRAY_COUNT(ids);++i)
    {
        const float top=first+i*72.f;
        const bool over=Press(x,top,w,64,ids[i]);
        const bool active=over||G.Choice==i;
        const auto color=active?Ink:Ivory;
        Rect(x,top,w,64,active?(over?Ivory:Brass):Base,active?1.f:.928f);
        if(!active)Rect(x,top+63,w,1,Border);
        Type(FString::Printf(TEXT("0%d"),i+1),x+19,top+22,20,active?Ink:Soft,Mono);
        Type(labels[i],x+72,top+16,30,color,Bold);
        Type(tips[i],x+w-44,top+23,16,active?Ink:Fade,Label,1);
        for(float s:{-1.f,1.f})Stroke(x+w-26,top+32+s*6,x+w-20,top+32,color,2.5f);
    }
    const TCHAR* lower[]={TEXT("How to play"),TEXT("Settings"),TEXT("Quit")};
    const EAction links[]={EAction::Orders,EAction::Options,EAction::Quit};
    const float positions[]={0,172,312};
    for(int j=0;j<3;++j)
    {
        const float a=x+positions[j];
        const bool focus=Press(a-7,first+366,j==0?146:110,43,links[j])||G.Choice==j+5;
        Type(lower[j],a,first+376,24,focus?Brass:Silver,Bold);
        if(focus)Rect(a,first+408,j==0?119:j==1?89:42,2,Brass);
    }
    const auto& id=Volga::Block(G.Map);
    const float bottom=Y+819;
    Rect(x,bottom-19,W-x-X-67,1,Ivory,.242f);
    Envelope(x+15,bottom+10,13,Brass);
    Type(TEXT("SQUAD COMBAT     /     3 V 3"),x+49,bottom,19,Brass,Label);
    Type(FString::Printf(TEXT("%02d    /    %s"),G.Map+1,UTF8_TO_TCHAR(id.name)),W-X-67,bottom,19,Ivory,Label,1.f,495,1.f,true);
}
void FPrint::Intro(const FString& title,const FString& eyebrow,const FString& sub)
{
    const float x=X+72;
    Type(eyebrow,x,Y+136,18,Brass,Label);
    Type(title,x-2,Y+167,56,Ivory,Bold,0.,720);
    Type(sub,x,Y+239,23,Silver,Regular,0.,740);
}
void FPrint::Dial()
{
    if(G.Page==EPage::Tag)
    {
        Intro(TEXT("Choose a call sign"),TEXT("SQUAD COMBAT    /    PRIVATE ROOM"),
            TEXT("This is the name your friends see in your private matches."));
        const float left=X+72,top=Y+315;
        Rect(left,top,529,92,Base);
        Edge(left,top,529,92,Brass,2.f);
        Type(G.Draft,left+22,top+18,52,Ivory,Mono,0,480);
        if(G.Draft.Len()<Volga::Play::Wire::TagLength&&std::fmod(G.Lifetime,1.)<.65)
            Rect(left+24+G.Draft.Len()*31.3f,top+69,28,3,Brass);
        Type(TEXT("Up to 8 letters or numbers. Leave blank to use the soldier's name."),left,top+115,22,Silver,Regular,0,716);
        Type(TEXT("Saved on this PC and shared only in the room you join."),left,top+154,20,Fade);
        Button(left,top+227,273,63,TEXT("Save   [Enter]"),EAction::SaveName,true);
        Button(left+292,top+227,215,63,TEXT("Clear   [Del]"),EAction::ClearName);
        Button(left,Y+769,195,53,TEXT("Cancel   [Esc]"),EAction::Back);
        return;
    }
    const bool joining=G.Page==EPage::Join;
    Intro(joining?TEXT("Join a private match"):TEXT("Connecting"),TEXT("SQUAD COMBAT    /    PRIVATE ROOM"),
        joining?TEXT("Enter the six-character code your host shares with you."):TEXT("Waiting for the match server."));
    const float x=X+72,y=Y+332;
    if(joining)
    {
        for(int i=0;i<6;++i)
        {
            const float a=x+i*89;
            const bool active=i==G.Entry.Len();
            Rect(a,y,76,96,active?Wash:Base);
            Edge(a,y,76,96,active?Brass:Border);
            if(i<G.Entry.Len())Type(FString::Chr(G.Entry[i]),a+38,y+19,54,Ivory,Mono,.5f);
            if(active&&std::fmod(G.Lifetime,1.)<.692)Rect(a+21,y+72,35,4,Brass);
        }
        Button(x,y+123,256,60,TEXT("Join match"),EAction::Start,true,0,G.Entry.Len()!=6);
        Button(x+271,y+123,120,60,TEXT("Paste"),EAction::Paste);
        Button(x+405,y+123,116,60,TEXT("Clear"),EAction::CodeClear);
        Type(TEXT("You can take an open bot seat during a round."),x,y+214,22,Fade);
    }
    else for(int i=0;i<16;++i)Rect(x+i*22,y,16,6,i<=int(G.Lifetime*14)%16?Brass:Border);
    Button(x,Y+769,171,53,joining?TEXT("Back   [Esc]"):TEXT("Cancel   [Esc]"),EAction::Back);
}
void FPrint::Unit()
{
    const bool privateRoom=G.Page==EPage::Room;
    const bool online=privateRoom||G.Page==EPage::Host;
    const bool host=G.Host();
    const auto& district=Volga::Block(G.Map);
    const float x=X+72,y=Y+112,w=746;
    Type(online?privateRoom?TEXT("PRIVATE ROOM"):TEXT("HOST A MATCH"):TEXT("PLAY AGAINST BOTS"),x,y+10,18,Brass,Label);
    const bool choosing=G.Page==EPage::Host;
    const bool hold=online&&G.HoldMode;
    if(choosing)
    {
        Type(TEXT("[T]   SWITCH MODE"),x+w,y+10,17,Fade,Mono,1.f);
        for(int index:{1,0})
        {
            const float a=x+(1-index)*378.f;
            const bool selected=hold==bool(index);
            const bool over=Press(a,y+39,368,51,EAction::Mode,index);
            Rect(a,y+39,368,51,selected?Brass:over?Bar:Base);
            Edge(a,y+39,368,51,selected||over?Brass:Border);
            Type(index?TEXT("Twin Houses"):TEXT("Dispatch"),a+18,y+49,27,selected?Ink:Ivory,Bold);
            Type(index?TEXT("HOLD"):TEXT("DELIVER"),a+349,y+57,16,selected?Ink:Silver,Label,1.f);
        }
    }
    else Type(hold?TEXT("Twin Houses"):TEXT("Dispatch"),x-1,y+37,49,Ivory,Bold);
    if(privateRoom)
    {
        Type(TEXT("ROOM CODE"),x+w-188,y+11,16,Fade,Label,1.f);
        Type(G.Online->Room.Code,x+w-188,y+37,42,Brass,Mono,1.f);
        Button(x+w-158,y+16,158,56,TEXT("Copy   [C]"),EAction::Copy);
    }
    else if(!choosing)Type(TEXT("3 V 3     /     FIRST TO THREE"),x+w,y+54,18,Silver,Label,1.f);
    Rect(x,y+102,w,1,Border);
    Type(hold?TEXT("01    CAPTURE AND HOLD"):TEXT("01    DISTRICT"),x,y+127,17,Brass,Label);
    if(online)Type(hold?TEXT("7 MIN     /     3 V 3"):TEXT("FIRST TO THREE     /     3 V 3"),x+w,y+127,17,Fade,Label,1.f);
    const float by=y+154;
    if(hold)
    {
        Rect(x,by,w,43,Wash);
        Rect(x,by,4,43,Brass);
        Type(TEXT("House 16 or 17"),x+17,by+8,23,Ivory,Bold);
        Type(TEXT("RANDOM EACH ROUND"),x+w-17,by+13,16,Brass,Label,1.f);
        Type(TEXT("Outnumber them inside for 8 seconds. Whoever holds it at the bell wins."),x,by+57,21,Silver,Regular,0.f,w);
    }
    else for(int i=0;i<Volga::DistrictCount;++i)
    {
        const float a=x+i*150.f;
        const bool over=host&&Press(a,by,145,43,EAction::Map,i);
        const bool active=i==G.Map;
        const FString title=UTF8_TO_TCHAR(Volga::Block(i).name);
        Rect(a,by,145,43,active?Brass:over?Border:Wash);
        Type(title,a+72.5f,by+12,18,active?Ink:Ivory,Bold,.5f,131);
    }
    if(!hold)Type(UTF8_TO_TCHAR(district.brief),x,by+57,21,Silver,Regular,0.f,w);
    Type(TEXT("02    PICK A KIT"),x,y+265,17,Brass,Label);
    Type(online?TEXT("Open seats play as bots"):TEXT("Bots take the other five seats"),x+w,y+264,19,Fade,Regular,1.f);
    for(int t=0;t<2;++t)
    {
        const float a=x+t*380;
        const auto color=t?Foe:Ally;
        Rect(a,y+303,5,21,color);
        Type(t?TEXT("SOVIET UNION"):TEXT("GERMANY"),a+16,y+303,20,Ivory,Caps);
        for(int n=0;n<3;++n)
        {
            const float b=y+338+n*66;
            const int i=2*n+t;
            const bool chosen=G.Slot==i;
            const bool filled=G.Human(i);
            const bool over=Press(a,b,366,58,EAction::Seat,i);
            Rect(a,b,366,58,chosen?0x34443e:over?Bar:Base,chosen?1.f:.935f);
            Edge(a,b,366,58,chosen?Brass:over?Silver:Bar);
            if(chosen)Rect(a,b,4,58,Brass);
            Emblem(a+29,b+29,n,chosen?Brass:color);
            Type(UTF8_TO_TCHAR(Volga::Play::Roles[n]),a+54,b+8,18,chosen?Brass:Ivory,Caps);
            Type(UTF8_TO_TCHAR(Volga::Play::Weapons[i].name),a+54,b+30,18,Silver,Mono);
            const bool owns=privateRoom&&G.Online->Room.Host==i;
            const auto tag=chosen?TEXT("YOU"):owns?TEXT("HOST"):filled?TEXT("PLAYER"):TEXT("BOT");
            Type(FString::Printf(TEXT("%s  /  %s"),*G.DisplayName(i),tag),a+352,b+20,17,
                chosen?Brass:filled?Ivory:Soft,Mono,1.f,144);
        }
    }
    const int role=Volga::Play::Class(G.Slot);
    const auto text=role==0?(hold?TEXT("Air   /   Barrage   /   Relay   /   Smoke   /   Satchel"):TEXT("Wire relay   /   Smoke   /   Mortars")):
        role==1?(hold?TEXT("Bolt action   /   Satchel charge"):TEXT("Bolt action   /   Precision fire")):TEXT("Light machine gun   /   Suppression");
    Type(text,x,y+546,23,Ivory,Bold,0,414);
    Type(FString::Printf(TEXT("%s    +    %d FRAG    +    1 DRESSING"),G.Slot%2?TEXT("TT-33"):TEXT("P38"),role==2?1:2),x+w,y+549,16,Fade,Mono,1.f,312);
    Rect(x,y+590,w,1,Border);
    Button(x,y+617,156,64,privateRoom?TEXT("Leave room"):TEXT("Back   [Esc]"),EAction::Back);
    const auto launch=privateRoom?host?TEXT("Start match   [Enter]"):TEXT("Waiting for host"):online?TEXT("Create room   [Enter]"):TEXT("Deploy   [Enter]");
    Button(x+390,y+617,w-390,64,launch,EAction::Start,true,0,!host);
    Type(privateRoom?TEXT("V   Talk to squad     /     F10   Mute radio"):online?TEXT("You'll get a room code before the match starts."):
        TEXT("Recover the satchel and bring it back to your desk."),x,y+704,19,Fade);
}
}
