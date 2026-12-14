#include <array>
#include <bitset>


// expander messaging

// from FM module to hardware: desired register state
struct Z2203FmMessage {
  bool valid = false;

  std::array<uint8_t, 256> registers{};
  std::bitset<256> validRegisters; // which registers are managed by the frontend

  std::array<uint8_t, 3> keyMasks{};
};

// from hardware to FM module
struct Z2203HardwareMessage {
  bool valid = false;
  bool interfaceConnected = false;
  int fmOutputId = -1;
};
