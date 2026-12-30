#pragma once
#include "Play/Rules.h"

namespace Volga::Gear
{
struct Pattern
{
    double front,rear,axis,hold,feed;
};
constexpr Pattern Models[]={
    {.675,.282,.049,.376,.357}, // MP 40
    {.717,.318,.046,.454,.376}, // PPSh
    {.953,.353,.039,.492,.285}, // Kar98k
    {1.037,.407,.0359,.513,.166},
    {1.045,.375,.068,.519,.32},
    {1.035,.361,.093,.506,.394},
    {.302,.099,.033,.19,.147},
    {.315,.118,.032,.193,.15}
};
Mesh Body(int gun,bool player);
Mesh Magazine(int gun,bool player);
Mesh Action(int gun);
Mesh SupportHand(int gun,int team);
Mesh FieldGlass(int team);
Mesh Case();
Mesh Telephone(int team);
Mesh Cloud(int variation);
}
