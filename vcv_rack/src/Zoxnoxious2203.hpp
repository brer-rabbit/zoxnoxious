#pragma once

#include <array>
#include <bitset>
#include <cstdint>


// expander messaging

// from FM module to hardware:
// desired register state.  With no knowledge of actual hardware state.
struct Z2203FmMessage {
  bool valid = false; // set when frontend publishes initialized snapshot

  std::array<uint8_t, 256> registers{}; // desired reg values indexed by address
  std::bitset<256> validRegisters; // which registers are managed by the frontend

  std::array<uint8_t, 3> keyMasks{}; // desired key-on state of the four ops
};

// from hardware to FM module
struct Z2203HardwareMessage {
  bool valid = false;
  bool interfaceConnected = false;
  int fmOutputId = -1;
};
