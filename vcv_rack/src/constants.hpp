#pragma once
#include <string>
#include "plugin.hpp"

namespace zox {
  
// maximum number of channels on a USB Audio interface
static constexpr int8_t maxAudioChannels = 72;
static constexpr int8_t maxAudioDevices = 1;
static constexpr int maxVoiceCards = 6;

static constexpr int8_t invalidSlot = -1;
static constexpr int8_t invalidOutputDeviceId = -1;
static constexpr int8_t invalidCvChannelOffset = -1;
static constexpr int8_t invalidMidiChannel = -1;
static constexpr uint8_t invalidCardId = 0;
static constexpr int invalidPrimaryDepth = -1;

static const std::string invalidCardOutputName = "----";

// frequency of polling events, drive by the OutputInterface
static constexpr int midiPollRateHz = 400;
static constexpr int graphPollRateHz = 30;

static constexpr uint8_t midiProgramChangeStatus = 0xC;

// for pole mixing modules
static constexpr float POLEMIX_VOLTAGE_SCALE = 10.0f / 8.f;

// this doesn't have a really good home other than here
inline void setMidiProgramChangeMessage(rack::midi::Message& midiOutMessage, int8_t midiChannel, int8_t program) {
  midiOutMessage.setSize(2);
  midiOutMessage.setChannel(midiChannel);
  midiOutMessage.setStatus(midiProgramChangeStatus);
  midiOutMessage.setNote(program);
}


}
