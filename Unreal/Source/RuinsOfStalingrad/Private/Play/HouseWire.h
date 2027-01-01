#pragma once
#include "Play/HouseTrial.h"
#include "Play/Wire.h"

namespace Volga::Play::Wire
{
// Each frame contains the street as it stands now and every active call.
// A late join needs no previous snapshots, even in overlapping barrages.
struct HouseFrame
{
    uint32_t seed=0;
    Occupation control;
    int orders=0;
    int flights[2]{},airWait[2]{},barrages[2]{},barrageWait[2]{};
    unsigned spent=0,release=0;
    std::array<Vec,Players> normals{};
    Breakage::Houses baseline;
    Breakage::Craters holes;
    Tram::Mask tram=0;
    std::vector<HouseStrike> active;
    void Restore(HouseTrial& replica,const Round& state) const;
};
void WriteHouses(Writer& out,const HouseTrial& trial,const Round& state);
bool ReadHouses(Reader& in,HouseFrame& frame,Round& state);
}
