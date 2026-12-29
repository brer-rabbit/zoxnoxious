#pragma once

#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>

#include "plugin.hpp"


namespace zox {

static constexpr float ym2203MasterClockHz = 3579500.f;
static constexpr int YM2203_NUM_CHANNELS = 3;
static constexpr int YM2203_NUM_OPERATORS = 4;

// expander messaging

// from FM module to hardware:
// desired register state.  With no knowledge of actual hardware state.
struct Z2203FmMessage {
  bool valid = false; // set when frontend publishes initialized snapshot

  std::array<uint8_t, 256> registers{}; // desired reg values indexed by address
  std::bitset<256> validRegisters; // which registers are managed by the frontend

  // current operator gate states w/ bits 0-3 corresponding to OP1-OP4
  std::array<uint8_t, YM2203_NUM_CHANNELS> keyMasks{};
  // Incremented on every operator gate transition.
  std::array<std::array<uint32_t, YM2203_NUM_OPERATORS>,
             YM2203_NUM_CHANNELS> keyTransitionCounts{};
};

// from hardware to FM module
struct Z2203HardwareMessage {
  bool valid = false;
  bool interfaceConnected = false;
  int fmOutputId = -1;
};

// Map normalized frequency knob and 1V/oct CV to C0-C8, as this is common between SSG & FM.
// Set clipped if it's outside the range
inline float calculateFrequencyHz(float knob, float cv, bool& clipped) {
  const float requestedVoltage = knob * 8.f + cv;

  clipped |= requestedVoltage < 0.f || requestedVoltage > 8.f;
  const float voltage = clamp(requestedVoltage, 0.f, 8.f);
  return rack::dsp::FREQ_C4 * std::exp2(voltage - 4.f);
}


// YM2203 operator register ordering is OP1, OP3, OP2, OP4.
static constexpr uint8_t fmOperatorOffsets[YM2203_NUM_OPERATORS] = {
  0x00, 0x08, 0x04, 0x0C
};

static constexpr uint8_t getOperatorRegisterAddress(
    uint8_t base, int channel, int op) {
  return base + fmOperatorOffsets[op] + channel;
}


} // namespace zox
