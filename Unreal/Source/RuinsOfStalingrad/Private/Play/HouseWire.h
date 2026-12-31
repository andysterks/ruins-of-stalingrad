#pragma once
#include "Play/HouseTrial.h"
#include "Play/Wire.h"

namespace Volga::Play::Wire
{
// Every frame is self-contained. The baseline is the last settled street.
// For an active strike the server also sends its exact damage schedule, so
// a player arriving during a collapse can join at the current stage.
struct HouseFrame
{
    uint32_t seed=0;
    Occupation control;
    int orders=0,author=0,elapsed=0;
    int flights[2]{},airWait[2]{},barrages[2]{},barrageWait[2]{};
    unsigned spent=0,release=0;
    std::array<Vec,Players> normals{};
    Breakage::Houses baseline;
    Breakage::Craters holes;
    Tram::Mask tram=0;
    bool busy=false;
    Breakage::Failure damage;
    void Restore(HouseTrial& replica,const Round& state) const;
};
void WriteHouses(Writer& out,const HouseTrial& trial,const Round& state);
bool ReadHouses(Reader& in,HouseFrame& frame,Round& state);
}
