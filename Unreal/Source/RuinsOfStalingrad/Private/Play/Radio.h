#pragma once
#include <array>
#include <cstdint>
#include <span>

// Each 20 ms mono block starts from its own predictor. Dropping a late
// block has no cascading effect on the next person's speech.
namespace Volga::Play::Radio
{
constexpr int Rate=16000, Samples=320, Length=163;
using Block=std::array<uint8_t,Length>;
using Audio=std::array<int16_t,Samples>;
Block Encode(std::span<const int16_t,Samples> input);
bool Decode(std::span<const uint8_t> packet,Audio& audio);
}
