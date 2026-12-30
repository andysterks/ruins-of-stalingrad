#pragma once

#include "Art/Form.h"
#include <array>

namespace Volga
{
// The same uniform pattern is shared with the two scale references in the
// machine hall. Local origin of each section is the joint it turns around.
enum Piece { Tunic, Helmet, LongGun, Thigh, Shin, Boot, Sleeve, Forearm, Hand,
    SideCount=Hand-Thigh+1, PieceCount=Hand+1+SideCount };
using FigureKit = std::array<Mesh,PieceCount>;
FigureKit TailorUniform(bool olive);
}
