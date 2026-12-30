#pragma once
#include "Meters.h"

namespace Volga
{
enum DistrictId { WorksBlock, Tenements, Granary, Landing, Station, DistrictCount };
struct Postcard
{
    Vec eye, subject;
};
struct District
{
    const char* name;
    const char* nickname;
    const char* brief;
    double west,east,depth,homeX;
    std::array<Vec,3> pickups;
    std::array<const char*,3> places;
    std::array<Postcard,4> views;
    bool tramStarts=false;
    Vec Home(int team) const
    {
        if(tramStarts)return {team?29.32:-29.32,2.81,0.};
        return {homeX,(team?1.:-1.)*(depth-3.7),0.};
    }
    Vec Exit(int team,double offset) const
    {
        if(tramStarts)return Home(team)+Vec{team?-5.7:5.7,-4.2+offset*.66,0.};
        const bool north=offset==0.?team!=0:offset>0.;
        return Home(team)+Vec{north?5.975:-5.975,team?-.295:.295,0.};
    }
    Vec Desk(int team) const {return Home(team)+Vec{0.,team?-8.65:8.65,0.};}
    Vec Center() const {return {(west+east)*.5,0.,0.};}
};
inline constexpr District Neighborhoods[]={
    {"MACHINE WORKS","Steel & steam","Slip under the track bed or cross the furnace floor.",
        -54.,10.5,34.,-28.95,
        {{{-26.9,0.,0.},{-42.3,.6,0.},{1.82,-.4,0.}}},
        {{"Sidings","Foundry","Machine hall"}},
        {{{{-32.6,-13.8,3.6},{-46.,.2,3.3}},{{-42.,11.7,1.62},{-46.,-.5,3.}},
          {{-25.2,19.,1.6},{-30.2,-8.,3.2}},{{-15.82,-8.61,2.14},{1.,5.44,4.21}}}}},
    {"TWIN HOUSES","Broken balconies","Two tenements look down on a stalled tram. Watch the upper windows.",
        -32.,32.,43.,0.,
        {{{0.,0.,0.},{-21.5,1.6,0.},{22.,-2.4,0.}}},
        {{"Tram stop","Wash house","East garden"}},
        {{{{-12.,-11.75,4.9},{3.,13.,3.7}},{{23.,7.,1.59},{-7.,-16.,4.2}},
          {{-2.7,1.,1.59},{-5.8,-15.,4.35}},{{-17.4,17.4,1.59},{-5.,24.,1.7}}}}},
    {"GRAIN ELEVATOR","Concrete giants","Cross the grain belt overhead or move in the shadows of the silos.",
        -35.,35.,46.,-.8,
        {{{-.8,0.,0.},{-23.95,2.72,0.},{21.89,-2.89,0.}}},
        {{"Grain belt","Weighbridge","Sack yard"}},
        {{{{-.68,-19.991,2.19},{.4,1.4,7.944}},{{18.48,22.36,1.61},{9.,2.51,5.65}},
          {{-11.,0.,6.08},{13.,1.,5.1}},{{2.79,-3.18,1.76},{-10.6,-4.69,3.36}}}}},
    {"VOLGA LANDING","Last ferry","Flank the freight sheds along the water. The quay is exposed.",
        -34.,30.,46.,-4.,
        {{{6.,-.1,0.},{-21.,0.,0.},{25.76,-.35,0.}}},
        {{"Crane apron","Freight shed","Riverwalk"}},
        {{{{12.,-23.6,3.65},{26.,2.5,4.8}},{{26.2,4.65,1.64},{21.,-15.,3.05}},
          {{-16.,-14.,1.54},{-20.,4.6,2.14}},{{-6.,-5.5,1.55},{27.,-.1,4.2}}}}},
    {"STATION SQUARE","The night train","Cut through a stranded coach or push across the frozen fountain.",
        -38.,38.,45.,-1.5,
        {{{-3.5,0.,0.},{-24.7,-.3,0.},{22.,0.,0.}}},
        {{"Ticket hall","Fountain","Platform 2"}},
        {{{{-26.5,-13.7,2.3},{-4.,1.,7.3}},{{14.,-17.,2.22},{22.,5.,4.69}},
          {{-6.,-9.4,1.61},{-4.,6.,3.7}},{{24.5,7.2,1.68},{11.,-7.,4.21}}}}}
};
static_assert(std::size(Neighborhoods)==DistrictCount);
inline const District& Block(int id,bool tramStarts=false)
{
    if(id==Tenements && tramStarts)
    {
        static constexpr District tram=[](){auto d=Neighborhoods[Tenements];d.tramStarts=true;return d;}();
        return tram;
    }
    return Neighborhoods[std::clamp(id,0,int(DistrictCount)-1)];
}
}
