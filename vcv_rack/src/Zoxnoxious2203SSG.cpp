#include <array>
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include "plugin.hpp"
#include "constants.hpp"
#include "modulehelpers.hpp"
#include "zcomponentlib.hpp"
#include "TurnsCountingKnob.hpp"
#include "ParticipantAdapter.hpp"
#include "Zoxnoxious2203.hpp"

namespace zox {

// Local SSG processing                          FM Expander
// Existing register builders                    Z2203FmMessage
//         |                                          |
// appendSsgRegisterWrites()                     appendFmRegisterWrites()
// SSG shadow comparison and sequencing          FM shadow comparison and sequencing
//         |                                          |
//         v                                          v
//         --------------------------------------------
//                              |
//                              v
//                  Combined ordered register-write list
//                        registerWrites()
//                              |
//                              v
//                        encodeRegisterWrites()
//                         transport encoding
//                              |
//                              v
//                        commitRegisterWrites()
//                         update both shadows


static constexpr float ssgEnvDivider = 1024.f;
static constexpr float ssgToneDivider = 64.f;  // 16 * prescaler
static constexpr float ssgMaxTonePeriod = 4095.f;
static constexpr float ssgMaxEnvPeriod = 65535.f;

static constexpr uint16_t INVALID_REGISTER_VALUE = 0x100;
static constexpr size_t SSG_REGISTER_COUNT = 14;
static constexpr size_t MAX_REGISTER_WRITES = 128;

// SSG Registers
static constexpr uint8_t chAFineRegister = 0x00;
static constexpr uint8_t chARoughRegister = 0x01;
static constexpr uint8_t chBFineRegister = 0x02;
static constexpr uint8_t chBRoughRegister = 0x03;
static constexpr uint8_t chCFineRegister = 0x04;
static constexpr uint8_t chCRoughRegister = 0x05;
static constexpr uint8_t noiseControlRegister = 0x06;
static constexpr uint8_t mixerControlRegister = 0x07;
static constexpr uint8_t levelAControlRegister = 0x08;
static constexpr uint8_t levelBControlRegister = 0x09;
static constexpr uint8_t levelCControlRegister = 0x0A;
static constexpr uint8_t envFrequencyFineRegister = 0x0B;
static constexpr uint8_t envFrequencyRoughRegister = 0x0C;
static constexpr uint8_t envShapeControlRegister = 0x0D;

static constexpr uint8_t releaseEnvelopeShape = 0x00;

// FM Registers
static constexpr uint8_t fmKeyControlRegister = 0x28;



struct RegisterWrite {
  uint8_t address;
  uint8_t value;
};
using RegisterWriteBuffer = std::array<RegisterWrite, MAX_REGISTER_WRITES>;


// 8-bit data to 7-bit encoding for MIDI that follows the MIDI spec:
// Z2203 Requests
// #  byte  desc
// -- ----  ----
// 0  0xF0  sysex
// 1  0x7D  test manufacturer
// 2  0x?F  Card sysex by slot
// 3  0x00  Bulk YM2203 register-write commands
// 4..N <variable> Encoded register address/value pairs
//          First transmitted byte contains high bits of the seven original bytes.
// N+1  0xF7  end sysex

static void encodeRegisterWrites(const RegisterWrite* writes, size_t writeCount,
                                 uint8_t cardSysex, std::vector<uint8_t>& bytes) {
  const size_t rawCount = 2 * writeCount;

  // Size includes SysEx header, MSB masks, payload and trailer
  bytes.resize(5 + rawCount + (rawCount + 6) / 7);
  size_t out = 0;

  bytes[out++] = 0xF0;
  bytes[out++] = 0x7D;
  bytes[out++] = cardSysex;
  bytes[out++] = 0x00; // bulk register write command

  for (size_t i = 0; i < rawCount;) {
    const size_t maskIndex = out++;
    uint8_t msbs = 0;

    for (unsigned bit = 0; bit < 7 && i < rawCount; ++bit, ++i) {
      const RegisterWrite& write = writes[i / 2];
      const uint8_t raw = (i % 2 == 0) ? write.address : write.value;
      msbs |= ((raw >> 7) & 1u) << bit;
      bytes[out++] = raw & 0x7F;
    }

    bytes[maskIndex] = msbs;
  }

  bytes[out++] = 0xF7;
}


struct Zoxnoxious2203SSG final : ParticipantAdapter, Participant {

  enum ParamId {
    FREQ_KNOB_PARAM,
    NOISE_FREQ_KNOB_PARAM,
    ENV_PERIOD_KNOB_PARAM,
    ENV_RELEASE_KNOB_PARAM,
    CH1_SQUARE_BUTTON_PARAM,
    CH1_NOISE_BUTTON_PARAM,
    CH1_ENV_BUTTON_PARAM,
    CH2_SQUARE_BUTTON_PARAM,
    CH2_NOISE_BUTTON_PARAM,
    CH2_ENV_BUTTON_PARAM,
    CH3_SQUARE_BUTTON_PARAM,
    CH3_NOISE_BUTTON_PARAM,
    CH3_ENV_BUTTON_PARAM,
    ENV_CONT_BUTTON_PARAM,
    ENV_ATT_BUTTON_PARAM,
    ENV_ALT_BUTTON_PARAM,
    ENV_HOLD_BUTTON_PARAM,
    PARAMS_LEN
  };
  enum InputId {
    CH1_LEVEL_INPUT,
    CH2_LEVEL_INPUT,
    CH3_LEVEL_INPUT,
    FREQ_INPUT,
    ENV_PERIOD_INPUT,
    NOISE_FREQ_INPUT,
    ENV_RELEASE_INPUT,
    ENV_TRIGGER_INPUT,
    ENV_GATE_INPUT,
    INPUTS_LEN
  };
  enum OutputId {
    OUTPUTS_LEN
  };
  enum LightId {
    CH1_SQUARE_BUTTON_LIGHT,
    CH1_NOISE_BUTTON_LIGHT,
    CH1_ENV_BUTTON_LIGHT,
    CH2_SQUARE_BUTTON_LIGHT,
    CH2_NOISE_BUTTON_LIGHT,
    CH2_ENV_BUTTON_LIGHT,
    CH3_SQUARE_BUTTON_LIGHT,
    CH3_NOISE_BUTTON_LIGHT,
    CH3_ENV_BUTTON_LIGHT,
    ENV_CONT_BUTTON_LIGHT,
    ENV_ATT_BUTTON_LIGHT,
    ENV_ALT_BUTTON_LIGHT,
    ENV_HOLD_BUTTON_LIGHT,
    FREQ_CLIP_LIGHT,
    ENUMS(COM_STATUS_LIGHT, 3),
    LIGHTS_LEN
  };

  // shadow of the SSG registers.  atomics for UI.
  std::array<uint16_t, SSG_REGISTER_COUNT> ssgSentRegisters;
  std::atomic<uint16_t> envelopeDisplayShape{INVALID_REGISTER_VALUE}; // read by UI
  std::atomic<uint16_t> envelopeDisplayPeriod{0};
  std::atomic<uint16_t> releaseDisplayPeriod{0};
  std::atomic<bool> envelopeDisplayShowRelease{false};

  std::string output1NameString;
  std::string output2NameString;

  // latch envelope trigger requests at sample rate, then send at MIDI control rate
  // similar with the gate.  Track last event by sample rate.
  dsp::SchmittTrigger envelopeTrigger;
  dsp::SchmittTrigger envelopeGate;
  bool envelopeTriggerPending = false;
  bool envelopeGateChanged = false;
  bool envelopeGateHigh = false;

  // expander messaging
  Z2203FmMessage fmMessages[2];

  // registers sent to YM2203: test it's a valid register and frontend specified new value
  std::array<uint8_t, 256> fmLastSentRegisters{};
  std::bitset<256> fmLastSentValid{};
  // FM operator key state, independently tracked per channel.
  // Key state is a bit tricky: FM module detects gates at audio rate,
  // transmit over expander is done at MIDI/control rate.  The business
  // rules enforced are:
  //   1. If one or more gate transitions have occurred since the
  //   previous control interval, invert the last transmitted gate
  //   state.
  //   2. Otherwise, reconcile the transmitted gate state with the
  //   actual input gate state.
  std::array<uint8_t, YM2203_NUM_CHANNELS> fmLastSentKeyMasks{}; // last xmit key state
  std::bitset<YM2203_NUM_CHANNELS> fmLastSentKeyValid{}; // whether key state is known
  // Transition counters from the last successfully consumed FM snapshot:
  std::array<std::array<uint32_t, YM2203_NUM_OPERATORS>,
             YM2203_NUM_CHANNELS> fmLastConsumedKeyTransitionCounts{};
  bool fmKeyTransitionCountsValid = false; // valid baseline from FM frontend
  bool fmKeyOffPending = false; // set to true for next MIDI poll to silence all channels

  Zoxnoxious2203SSG() {
    setParticipant(this);
    setLightEnum(COM_STATUS_LIGHT);

    config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

    configParam(FREQ_KNOB_PARAM, 0.f, 1.f, 0.5f, "Frequency", " V", 0.f, 8.f);

    configSwitch(CH1_SQUARE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch1 Square", {"Off", "On"});
    configSwitch(CH1_NOISE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch1 Noise", {"Off", "On"});
    configSwitch(CH1_ENV_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch1 Envelope", {"Off", "On"});
    configSwitch(CH2_SQUARE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch2 Square", {"Off", "On"});
    configSwitch(CH2_NOISE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch2 Noise", {"Off", "On"});
    configSwitch(CH2_ENV_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch2 Envelope", {"Off", "On"});
    configSwitch(CH3_SQUARE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch3 Square", {"Off", "On"});
    configSwitch(CH3_NOISE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch3 Noise", {"Off", "On"});
    configSwitch(CH3_ENV_BUTTON_PARAM, 0.f, 1.f, 0.f, "Ch3 Envelope", {"Off", "On"});

    configSwitch(ENV_CONT_BUTTON_PARAM, 0.f, 1.f, 0.f, "Env Continue", {"Off", "On"});
    configSwitch(ENV_ATT_BUTTON_PARAM, 0.f, 1.f, 0.f, "Env Attack", {"Off", "On"});
    configSwitch(ENV_ALT_BUTTON_PARAM, 0.f, 1.f, 0.f, "Env Alternate", {"Off", "On"});
    configSwitch(ENV_HOLD_BUTTON_PARAM, 0.f, 1.f, 0.f, "Env Hold", {"Off", "On"});

    configParam(NOISE_FREQ_KNOB_PARAM, 0.f, 31.f, 31.f, "Noise Frequency");
    paramQuantities[NOISE_FREQ_KNOB_PARAM]->snapEnabled = true;

    configParam(ENV_PERIOD_KNOB_PARAM, 0.f, 1.f, 0.5f, "Env Sustain Period");
    configParam(ENV_RELEASE_KNOB_PARAM, 0.f, 1.f, 0.5f, "Env Release Period");

    configInput(FREQ_INPUT, "Frequency CV x3");
    configInput(ENV_PERIOD_INPUT, "Env Sustain Period");
    configInput(NOISE_FREQ_INPUT, "Noise Frequency");
    configInput(ENV_RELEASE_INPUT, "Env Release Period");
    configInput(ENV_TRIGGER_INPUT, "Env Trigger");
    configInput(ENV_GATE_INPUT, "Env Gate");
    configInput(CH1_LEVEL_INPUT, "Ch1 Level");
    configInput(CH2_LEVEL_INPUT, "Ch2 Level");
    configInput(CH3_LEVEL_INPUT, "Ch3 Level");

    configLight(COM_STATUS_LIGHT, "Connection Status");

    ssgSentRegisters.fill(INVALID_REGISTER_VALUE);

    output1NameString.reserve(16);
    output1NameString = invalidCardOutputName;
    output2NameString.reserve(16);
    output2NameString = invalidCardOutputName;

    rightExpander.producerMessage = &fmMessages[0];
    rightExpander.consumerMessage = &fmMessages[1];
  }

  /* Participant interface */
  int64_t getModuleId() override {
    return getId();
  }

  void pullSamples(const rack::engine::Module::ProcessArgs &args, dsp::Frame<maxAudioChannels> &sharedFrame, int offset) override {

    // coalesce gate and trigger events between MIDI control cycles.
    // Final gate state derermines whether to restart selected env or init release.
    // | Events between pullMidi() calls        | Final gate state | Action |
    // |---                                     |---               | ---|
    // | Gate rises                             | High             | Attack |
    // | Gate falls                             | Low              | Release |
    // | Gate rises, then falls                 | Low              | Release |
    // | Gate falls, then rises                 | High             | Attack |
    // | Trigger fires and gate falls           | Low              | Release |
    // | Trigger fires and gate rises           | High             | Attack |
    // | Trigger fires while gate remains high  | High             | Retrigger |

    if (envelopeTrigger.process(inputs[ENV_TRIGGER_INPUT].getVoltage(), 0.1f, 1.f)) {
      envelopeTriggerPending = true;
    }

    // Process gate and detect either edge.
    envelopeGate.process(inputs[ENV_GATE_INPUT].getVoltage(), 0.1f, 1.f);
    const bool gateHigh = envelopeGate.isHigh();
    if (gateHigh != envelopeGateHigh) {
      envelopeGateHigh = gateHigh;
      envelopeGateChanged = true;
    }
  }


  bool pullMidi(const rack::engine::Module::ProcessArgs &args, uint32_t clockDivision,
                int midiChannel, midi::Message &midiMessage) override {
    RegisterWriteBuffer registerWrites;
    size_t writeCount = 0;
    const Z2203FmMessage* consumedFmSnapshot = nullptr;
    bool fmExpanderPresent = isFmExpanderPresent();

    appendSsgRegisterWrites(registerWrites, writeCount);

    if (fmKeyOffPending) {
      if (appendFmKeyOffWrites(registerWrites, writeCount)) {
        fmKeyOffPending = false;
      }
    }
    else if (fmExpanderPresent) {
      const auto *fromFm = static_cast<const Z2203FmMessage*>(rightExpander.consumerMessage);
      if (fromFm->valid) {
        appendFmRegisterWrites(*fromFm, registerWrites, writeCount);
        // key writes should be after frequency and op config
        if (appendFmKeyWrites(*fromFm, registerWrites, writeCount)) {
          consumedFmSnapshot = fromFm;
        }
      }
    }

    // all registers calculated.  Send anything that changed or requires a write.
    if (writeCount > 0) {
      const uint8_t cardSysex = 0x0F + (midiChannel << 4); // channel should be 0-7
      encodeRegisterWrites(registerWrites.data(), writeCount,
                           cardSysex, midiMessage.bytes);
      commitRegisterWrites(registerWrites, writeCount);
    }

    // Acknowledge FM gate events, independently of MIDI traffic.
    if (consumedFmSnapshot) {
      commitFmKeyTransitions(*consumedFmSnapshot);
    }

    if (fmExpanderPresent) {
      Z2203HardwareMessage *toFmModule =
        static_cast<Z2203HardwareMessage*>(rightExpander.module->leftExpander.producerMessage);
      toFmModule->nextPullMidiFrame = args.frame + clockDivision;
      rightExpander.module->leftExpander.requestMessageFlip();
    }

    return writeCount > 0;
  }


  static constexpr uint8_t hardwareId = 0x08;
  uint8_t getHardwareId() const override {
    return hardwareId;
  }


  bool pullGraphInfo(ParticipantGraphInfo& info) override {
    info.moduleId = getId();
    info.hardwareId = hardwareId;
    info.slotNum = lifecycle.slotNum;
    info.output1Weight = 0.f;
    info.output2Weight = 0.f;
    info.source1.valid = false;
    info.source2.valid = false;
    return true;
  }


  void onAttach() override {
    ssgSentRegisters.fill(INVALID_REGISTER_VALUE);
    fmLastSentValid.reset();
    fmLastSentKeyValid.reset();
    fmKeyTransitionCountsValid = false;

    if (lifecycle.nameService == nullptr) {
      return;
    }
    auto *ptr1 = lifecycle.nameService->getNamePtr(lifecycle.slotNum * 2);
    auto *ptr2 = lifecycle.nameService->getNamePtr(lifecycle.slotNum * 2 + 1);
    output1NameString = ptr1 ? *ptr1 : invalidCardOutputName;
    output2NameString = ptr2 ? *ptr2 : invalidCardOutputName;
  }

  void onExpanderChange(const ExpanderChangeEvent& e) override {
    // on connect:
    // - Invalidate the FM register transmission cache
    // - Require a fresh, valid FM snapshot (happens next pullMidi() cycle
    // - Synchronize the hardware with the new frontend
    // - Set state to send note off for all channels
    if (e.side != 1) {
      return;
    }

    // Silence all FM operators on the next MIDI poll.
    fmKeyOffPending = true;

    // Require complete synchronization with the new FM expander.
    fmLastSentValid.reset();
    fmLastSentKeyValid.reset();
    fmKeyTransitionCountsValid = false;

    // Require a fresh snapshot from the new FM expander.
    for (auto& message : fmMessages) {
      message.valid = false;
    }
  }


private:
  bool readLightedSwitch(ParamId paramId, LightId lightId) {
    const bool enabled = params[paramId].getValue() > 0.5f;
    lights[lightId].setBrightness(enabled ? 1.f : 0.f);
    return enabled;
  }


  uint16_t buildTonePeriod(uint8_t channel, bool& clipped) {
    // tone is 12 bits so it's handled a tad differently.
    // Calculate the 12 bit frequency, using Rack's C4 == 0V as
    // the standard.  Map combined knob & CV to C0-C8.
    const float frequency = calculateFrequencyHz(params[FREQ_KNOB_PARAM].getValue(),
                                                 inputs[FREQ_INPUT].getPolyVoltage(channel),
                                                 clipped);
    const float period = ym2203MasterClockHz / (ssgToneDivider * frequency);
    return static_cast<uint16_t>(std::round(clamp(period, 1.f, ssgMaxTonePeriod)));
  }

  uint16_t buildEnvPeriod(ParamId paramId, InputId inputId) {
    // env is 16 bits so it's handled a tad differently
    // exponential period control: 10 V spans the full 16-octave range
    const float periodBias = params[paramId].getValue() * 16.f;
    const float periodOffset = inputs[inputId].getVoltage() * 1.6f;
    const float exponent = clamp(periodBias + periodOffset, 0.f, 16.f);
    const float period = std::exp2(exponent);

    return static_cast<uint16_t>(std::round(clamp(period, 1.f, ssgMaxEnvPeriod)));
  }


  uint8_t buildNoiseGenRegister() {
    // low values is higher frequency on YM2203.  Invert so UI zero is low freq.
    const float noiseFreqBias = params[NOISE_FREQ_KNOB_PARAM].getValue();
    const float noiseFreqOffset = inputs[NOISE_FREQ_INPUT].getVoltage() * 3.1f;
    return static_cast<uint8_t>(
      std::round(31.f - clamp(noiseFreqBias + noiseFreqOffset, 0.f, 31.f)));
  }

  uint8_t buildMixerRegister() {
    // Odd. Mixer enables are active low.
    uint8_t value = 0xFF;

    if (readLightedSwitch(CH1_SQUARE_BUTTON_PARAM, CH1_SQUARE_BUTTON_LIGHT)) {
      value &= ~(1u << 0);
    }
    if (readLightedSwitch(CH2_SQUARE_BUTTON_PARAM, CH2_SQUARE_BUTTON_LIGHT)) {
      value &= ~(1u << 1);
    }
    if (readLightedSwitch(CH3_SQUARE_BUTTON_PARAM, CH3_SQUARE_BUTTON_LIGHT)) {
      value &= ~(1u << 2);
    }
    if (readLightedSwitch(CH1_NOISE_BUTTON_PARAM, CH1_NOISE_BUTTON_LIGHT)) {
      value &= ~(1u << 3);
    }
    if (readLightedSwitch(CH2_NOISE_BUTTON_PARAM, CH2_NOISE_BUTTON_LIGHT)) {
      value &= ~(1u << 4);
    }
    if (readLightedSwitch(CH3_NOISE_BUTTON_PARAM, CH3_NOISE_BUTTON_LIGHT)) {
      value &= ~(1u << 5);
    }

    return value;
  }


  uint8_t buildEnvelopeShapeRegister() {
    uint8_t value = 0x00;

    if (readLightedSwitch(ENV_HOLD_BUTTON_PARAM, ENV_HOLD_BUTTON_LIGHT)) {
      value |= (1u << 0);
    }

    if (readLightedSwitch(ENV_ALT_BUTTON_PARAM, ENV_ALT_BUTTON_LIGHT)) {
      value |= (1u << 1);
    }

    if (readLightedSwitch(ENV_ATT_BUTTON_PARAM, ENV_ATT_BUTTON_LIGHT)) {
      value |= (1u << 2);
    }

    if (readLightedSwitch(ENV_CONT_BUTTON_PARAM, ENV_CONT_BUTTON_LIGHT)) {
      value |= (1u << 3);
    }
    else {
      // ALT & HOLD are don't cares if CONT is zero.  Extinguish light.
      value &= ~0x03u;
      lights[ENV_ALT_BUTTON_LIGHT].setBrightness(0.f);
      lights[ENV_HOLD_BUTTON_LIGHT].setBrightness(0.f);
    }

    return value;
  }

  uint8_t buildLevelRegister(InputId inputId, ParamId envParamId, LightId envLightId) {
    if (readLightedSwitch(envParamId, envLightId)) {
      return 0x10;
    }

    if (!inputs[inputId].isConnected()) {
      return 0x00;
    }

    // 4 bits / 16 values for level
    const float voltage = clamp(inputs[inputId].getVoltage(), 0.f, 10.f);
    return static_cast<uint8_t>(std::round(voltage * 1.5f));
  }


  void appendIfChanged(uint8_t address, uint8_t value,
                       RegisterWriteBuffer& writes,
                       size_t& writeCount, bool forceWrite = false) {
    if (forceWrite || ssgSentRegisters[address] != value) {
      writes[writeCount++] = {address, value};
    }
  }

  void appendPeriod(uint8_t fineRegister, uint8_t coarseRegister, uint16_t period,
                    RegisterWriteBuffer& writes, size_t& writeCount) {
    appendIfChanged(fineRegister, period & 0xFF, writes, writeCount);
    appendIfChanged(coarseRegister, (period >> 8) & 0xFF, writes, writeCount);
  }

  void appendSsgRegisterWrites(RegisterWriteBuffer &writes, size_t& writeCount) {
    // detect state changes

    appendIfChanged(noiseControlRegister, buildNoiseGenRegister(), writes, writeCount);
    appendIfChanged(mixerControlRegister, buildMixerRegister(), writes, writeCount);
    appendIfChanged(levelAControlRegister,
                    buildLevelRegister(CH1_LEVEL_INPUT, CH1_ENV_BUTTON_PARAM, CH1_ENV_BUTTON_LIGHT),
                    writes, writeCount);
    appendIfChanged(levelBControlRegister,
                    buildLevelRegister(CH2_LEVEL_INPUT, CH2_ENV_BUTTON_PARAM, CH2_ENV_BUTTON_LIGHT),
                    writes, writeCount);
    appendIfChanged(levelCControlRegister,
                    buildLevelRegister(CH3_LEVEL_INPUT, CH3_ENV_BUTTON_PARAM, CH3_ENV_BUTTON_LIGHT),
                    writes, writeCount);

    // do tone writes before envelope changes
    bool freqClipped = false;
    appendPeriod(chAFineRegister, chARoughRegister, buildTonePeriod(0, freqClipped),
                 writes, writeCount);
    appendPeriod(chBFineRegister, chBRoughRegister, buildTonePeriod(1, freqClipped),
                 writes, writeCount);
    appendPeriod(chCFineRegister, chCRoughRegister, buildTonePeriod(2, freqClipped),
                 writes, writeCount);

    lights[FREQ_CLIP_LIGHT].setBrightness(freqClipped);

    // envelope logic
    const bool releasing = inputs[ENV_GATE_INPUT].isConnected() && !envelopeGateHigh;
    const bool forceWrite = envelopeGateChanged || (envelopeTriggerPending && !releasing);
    const uint8_t selectedShape = buildEnvelopeShapeRegister(); // side effect: light buttons
    const uint8_t effectiveShape = releasing ? releaseEnvelopeShape : selectedShape;

    // user is allowed separate periods for primary envelope versus release
    const uint16_t envelopePeriod = buildEnvPeriod(ENV_PERIOD_KNOB_PARAM, ENV_PERIOD_INPUT);
    const uint16_t releasePeriod = buildEnvPeriod(ENV_RELEASE_KNOB_PARAM, ENV_RELEASE_INPUT);


    // writing shape register restart the hardware env.  Make use of this.
    const uint16_t effectivePeriod = releasing ? releasePeriod : envelopePeriod;

    appendPeriod(envFrequencyFineRegister, envFrequencyRoughRegister,
                 effectivePeriod, writes, writeCount);

    appendIfChanged(envShapeControlRegister, effectiveShape,
                    writes, writeCount, forceWrite);

    // UI related elements
    envelopeDisplayPeriod.store(envelopePeriod, std::memory_order_relaxed);
    releaseDisplayPeriod.store(releasePeriod, std::memory_order_relaxed);
    envelopeDisplayShape.store(selectedShape, std::memory_order_relaxed);
    envelopeDisplayShowRelease.store(inputs[ENV_GATE_INPUT].isConnected(), std::memory_order_relaxed);

    // reset state before any returns
    envelopeTriggerPending = false;
    envelopeGateChanged = false;
  }


  //
  // FM Handling
  //

  bool isFmExpanderPresent() const {
    return rightExpander.module &&
      rightExpander.module->model == modelZoxnoxious2203FMMulti;
  }

  void appendFmRegisterWrites(const Z2203FmMessage& fromFm,
                              RegisterWriteBuffer& registerWrites,
                              size_t& writeCount) {
    // TODO: Timer and channel mode configuration.
    //appendFmTimerWrites(fromFm, registerWrites, writeCount);

    // Operator parameters.
    appendFmRegisterRange(fromFm, 0x30, 0x9E, registerWrites, writeCount);

    // Channel algorithm and feedback.
    appendFmRegisterRange(fromFm, 0xB0, 0xB2, registerWrites, writeCount);

    // Channel frequency registers require paired writes.
    appendFmFrequencyWrites(fromFm, registerWrites, writeCount);

    // TODO: Independent operator frequencies in CH3 special mode.
    //appendFmCh3FrequencyWrites(fromFm, registerWrites, writeCount);
  }


  void appendFmRegisterRange(const Z2203FmMessage& fromFm,
                             int firstAddress, int lastAddress,
                             RegisterWriteBuffer& registerWrites,
                             size_t& writeCount) {
    for (int address = firstAddress; address <= lastAddress; ++address) {
      if (!fromFm.validRegisters.test(address)) {
        continue;
      }

      const uint8_t value = fromFm.registers[address];

      if (fmLastSentValid.test(address) && fmLastSentRegisters[address] == value) {
        continue;
      }

      if (writeCount >= registerWrites.size()) {
        WARN("appending FM registers full; skipping register addr %d and beyond", address);
        return;
      }

      registerWrites[writeCount++] = { static_cast<uint8_t>(address), value };
    }
  }


  void appendFmFrequencyWrites(const Z2203FmMessage& fromFm,
                               RegisterWriteBuffer& registerWrites,
                               size_t& writeCount) {

    for (int channel = 0; channel < YM2203_NUM_CHANNELS; ++channel) {
      const uint8_t highAddress = 0xA4 + channel;
      const uint8_t lowAddress = 0xA0 + channel;

      // Both halves must be available before updating the frequency.
      if (!fromFm.validRegisters.test(highAddress) || !fromFm.validRegisters.test(lowAddress)) {
        continue;
      }

      const uint8_t highValue = fromFm.registers[highAddress];
      const uint8_t lowValue = fromFm.registers[lowAddress];

      const bool highChanged =
        !fmLastSentValid.test(highAddress) || fmLastSentRegisters[highAddress] != highValue;

      const bool lowChanged =
        !fmLastSentValid.test(lowAddress) || fmLastSentRegisters[lowAddress] != lowValue;

      if (!highChanged && !lowChanged) {
        continue;
      }

      // Reserve space for the complete frequency register pair.
      if (writeCount + 2 > registerWrites.size()) {
        return;
      }

      // YM2203 shares the frequency high-byte latch across channels.
      // Writing the low byte commits both halves to the selected channel.
      registerWrites[writeCount++] = {highAddress, highValue};
      registerWrites[writeCount++] = {lowAddress, lowValue};
    }
  }



  void commitFmKeyTransitions(const Z2203FmMessage& fromFm) {
    fmLastConsumedKeyTransitionCounts = fromFm.keyTransitionCounts;
    fmKeyTransitionCountsValid = true;
  }

  // record that the register has been sent via MIDI to hardware.  Assume hardware accepts.
  void commitRegisterWrites(const RegisterWriteBuffer& writes, size_t writeCount) {
    for (size_t i = 0; i < writeCount; ++i) {
      const RegisterWrite& write = writes[i];

      if (write.address < SSG_REGISTER_COUNT) {
        ssgSentRegisters[write.address] = write.value;
      }
      else if (write.address == fmKeyControlRegister) {
        const uint8_t channel = write.value & 0x03;
        const uint8_t keyMask = write.value >> 4;

        if (channel < fmLastSentKeyMasks.size()) {
          fmLastSentKeyMasks[channel] = keyMask;
          fmLastSentKeyValid.set(channel);
        }
      }
      else {
        fmLastSentRegisters[write.address] = write.value;
        fmLastSentValid.set(write.address);
      }
    }
  }


  uint8_t calculateCoalescedKeyMask(const Z2203FmMessage& fromFm, size_t channel) const {
    const uint8_t actualKeyMask = fromFm.keyMasks[channel] & 0x0F;

    // Previous  Actual  Transition  Next  Reason
    // ----------------------------------------------------------
    //    OFF     OFF       Yes      ON    Preserve short trigger
    //    ON      ON        Yes      OFF   Preserve retrigger
    //    OFF     ON        No       ON    Reconcile
    //    ON      OFF       No       OFF   Reconcile

    // Initial synchronization: no valid history to coalesce
    if (!fmKeyTransitionCountsValid || !fmLastSentKeyValid.test(channel)) {
      return actualKeyMask;
    }

    const uint8_t lastSentKeyMask = fmLastSentKeyMasks[channel];

    // Identify operators with one or more unconsumed gate transitions
    uint8_t transitionMask = 0;

    for (int op = 0; op < YM2203_NUM_OPERATORS; ++op) {
      if (fromFm.keyTransitionCounts[channel][op] !=
          fmLastConsumedKeyTransitionCounts[channel][op]) {
        transitionMask |= (1u << op);
      }
    }

    // Toggle operators with pending transitions or whose transmitted
    // state differs from their actual gate state
    const uint8_t reconcileMask = lastSentKeyMask ^ actualKeyMask;

    return lastSentKeyMask ^ (transitionMask | reconcileMask);
  }


  bool appendFmKeyWrites(const Z2203FmMessage& fromFm, RegisterWriteBuffer& registerWrites,
                         size_t& writeCount) {
    // conservative check for space to process all three channels
    if (writeCount + YM2203_NUM_CHANNELS > registerWrites.size()) {
      return false;
    }

    for (size_t channel = 0; channel < fromFm.keyMasks.size(); ++channel) {
      const uint8_t keyMask = calculateCoalescedKeyMask(fromFm, channel);

      if (fmLastSentKeyValid.test(channel) && fmLastSentKeyMasks[channel] == keyMask) {
        // no need to write
        continue;
      }

      // Bits 7-4: operator key states, bits 1-0: channel
      const uint8_t value = (keyMask << 4) | channel;
      registerWrites[writeCount++] = {fmKeyControlRegister, value};
    }
    return true;
  }

  // send note off for all channels
  bool appendFmKeyOffWrites(RegisterWriteBuffer& registerWrites, size_t& writeCount) {
    // reserve space to release all FM channels together
    if (writeCount + YM2203_NUM_CHANNELS > registerWrites.size()) {
      return false;
    }

    // register 0x28 with operator bits cleared releases all operators
    for (uint8_t channel = 0; channel < YM2203_NUM_CHANNELS; ++channel) {
      registerWrites[writeCount++] = {fmKeyControlRegister, channel};
    }

    return true;
  }

};




static constexpr int numSegments = 4;
static constexpr float margin = 3.f;

struct EnvelopeSegment {
  float start;
  float end;
};

struct WaveformGeometry {
  float segmentWidth;
  float height;

  float x(float segment) const {
    return margin + segment * segmentWidth;
  }

  float y(float level) const {
    return margin + height * (1.f - level);
  }
};

enum class DisplayColor { Green, White };

static NVGcolor displayColor(DisplayColor color, float a = 1.f) {
  switch (color) {
  case DisplayColor::White:
    return nvgRGBAf(0.83f, 0.92f, 0.99f, a);
  case DisplayColor::Green:
  default:
    return nvgRGBAf(0.70f, 0.88f, 0.78f, a);
  }
}

// helper for UI formatting of a readable period for envelope & release
static void formatPeriod(char* buffer, size_t size,
                         uint16_t period, const char* label) {
  const float ms = 1000.f * period * ssgEnvDivider / ym2203MasterClockHz;

  if (ms < 0.9995f) {
    std::snprintf(buffer, size, "%s: %.0f us", label, ms * 1000.f);
  }
  else if (ms < 9.95f) {
    std::snprintf(buffer, size, "%s: %.1f ms", label, ms);
  }
  else if (ms < 999.5f) {
    std::snprintf(buffer, size, "%s: %.0f ms", label, ms);
  }
  else {
    std::snprintf(buffer, size, "%s: %.1f s", label, ms / 1000.f);
  }
}

struct SsgEnvelopeDisplay : LedDisplay {
  Zoxnoxious2203SSG* module = nullptr;
  std::array<struct EnvelopeSegment, numSegments> segments{};

  void buildEnvelopeSegments(uint8_t shape) {
    // extract the bits from the shape register
    const bool cont = shape & 0x08;
    const bool att  = shape & 0x04;
    const bool alt  = shape & 0x02;
    const bool hold = shape & 0x01;

    const float start = att ? 0.f : 1.f;
    const float end   = att ? 1.f : 0.f;

    segments[0] = {start, end};

    for (int i = 1; i < numSegments; ++i) {
      if (!cont) {
        segments[i] = {0.f, 0.f};
      }
      else if (hold) {
        const float level = alt ? start : end;
        segments[i] = {level, level};
      }
      else if (alt && (i % 2)) {
        segments[i] = {end, start};
      }
      else {
        segments[i] = {start, end};
      }
    }
  }

  void drawLayer(const DrawArgs& args, int layer) override {
    LedDisplay::drawLayer(args, layer);

    if (layer != 1 || !module) {
      return;
    }

    const uint16_t shape = module->envelopeDisplayShape.load(std::memory_order_relaxed);

    if (shape == INVALID_REGISTER_VALUE) {
      return;
    }

    const bool showRelease = module->envelopeDisplayShowRelease.load(std::memory_order_relaxed);

    const float left = margin;
    const float right = box.size.x - margin;
    const float top = margin;
    const float bottom = box.size.y - 4.f * margin;
    const float textY = box.size.y - 2.f * margin;

    const float segmentCount = numSegments + (showRelease ? 1.5f : 0.f);

    const WaveformGeometry geometry {
      (right - left) / segmentCount,
      bottom - top
    };

    buildEnvelopeSegments(static_cast<uint8_t>(shape));
    drawEnvelope(args, geometry);
    char periodDisplayText[24];
    formatPeriod(periodDisplayText, sizeof(periodDisplayText),
                 module->envelopeDisplayPeriod.load(std::memory_order_relaxed),
                 "E");

    drawText(args, Vec(left, textY), periodDisplayText, 8.f,
             NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
             DisplayColor::Green);

    if (showRelease) {
      drawRelease(args, geometry);
      formatPeriod(periodDisplayText, sizeof(periodDisplayText),
                   module->releaseDisplayPeriod.load(std::memory_order_relaxed),
                   "R");

      drawText(args, Vec(right, textY), periodDisplayText, 8.f,
               NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE,
               DisplayColor::White);
    }
  }

  void drawEnvelope(const DrawArgs& args, const WaveformGeometry& g) {
    nvgBeginPath(args.vg);
    nvgMoveTo(args.vg, g.x(0.f), g.y(segments[0].start));

    for (int i = 0; i < numSegments; ++i) {
      nvgLineTo(args.vg, g.x(i),       g.y(segments[i].start));
      nvgLineTo(args.vg, g.x(i + 1.f), g.y(segments[i].end));
    }

    nvgStrokeColor(args.vg, displayColor(DisplayColor::Green));
    nvgStrokeWidth(args.vg, 1.f);
    nvgStroke(args.vg);
  }

  void drawRelease(const DrawArgs& args, const WaveformGeometry& g) {
    const float start = numSegments + 0.5f;

    nvgBeginPath(args.vg);

    nvgMoveTo(args.vg, g.x(start),       g.y(1.f));
    nvgLineTo(args.vg, g.x(start + 1.f), g.y(0.f));

    nvgStrokeColor(args.vg, displayColor(DisplayColor::White));
    nvgStrokeWidth(args.vg, 1.f);
    nvgStroke(args.vg);
  }

  void drawText(const DrawArgs& args, Vec p, const char* text, float size,
                int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
                DisplayColor color = DisplayColor::Green) {
    nvgFontSize(args.vg, size);
    nvgFontFaceId(args.vg, APP->window->uiFont->handle);
    nvgTextAlign(args.vg, align);
    nvgFillColor(args.vg, displayColor(color));
    nvgText(args.vg, p.x, p.y, text, NULL);
  }

};




struct Zoxnoxious2203SSGWidget : ModuleWidget {

  Zoxnoxious2203SSGWidget(Zoxnoxious2203SSG* module) {
    setModule(module);
    setPanel(createPanel(asset::plugin(pluginInstance, "res/Zoxnoxious2203SSG.svg")));

    addChild(createWidget<ScrewSlottedKnurled>(Vec(RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

    auto* knob = createParamCentered<TurnsCountingKnob>(
      mm2px(Vec(14.0, 24.677)),
      module,
      Zoxnoxious2203SSG::FREQ_KNOB_PARAM);
    knob->setTurns(8);
    addParam(knob);

    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(34.592, 38.716)), module, Zoxnoxious2203SSG::ENV_CONT_BUTTON_PARAM, Zoxnoxious2203SSG::ENV_CONT_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(44.412, 38.716)), module, Zoxnoxious2203SSG::ENV_ATT_BUTTON_PARAM, Zoxnoxious2203SSG::ENV_ATT_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(54.412, 38.733)), module, Zoxnoxious2203SSG::ENV_ALT_BUTTON_PARAM, Zoxnoxious2203SSG::ENV_ALT_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(64.232, 38.733)), module, Zoxnoxious2203SSG::ENV_HOLD_BUTTON_PARAM, Zoxnoxious2203SSG::ENV_HOLD_BUTTON_LIGHT));

    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(79.64, 22.677)), module, Zoxnoxious2203SSG::CH1_SQUARE_BUTTON_PARAM, Zoxnoxious2203SSG::CH1_SQUARE_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(92.961, 22.677)), module, Zoxnoxious2203SSG::CH1_NOISE_BUTTON_PARAM, Zoxnoxious2203SSG::CH1_NOISE_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(79.64, 35.491)), module, Zoxnoxious2203SSG::CH1_ENV_BUTTON_PARAM, Zoxnoxious2203SSG::CH1_ENV_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(79.64, 61.227)), module, Zoxnoxious2203SSG::CH2_SQUARE_BUTTON_PARAM, Zoxnoxious2203SSG::CH2_SQUARE_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(92.961, 61.227)), module, Zoxnoxious2203SSG::CH2_NOISE_BUTTON_PARAM, Zoxnoxious2203SSG::CH2_NOISE_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(79.64, 73.869)), module, Zoxnoxious2203SSG::CH2_ENV_BUTTON_PARAM, Zoxnoxious2203SSG::CH2_ENV_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(79.64, 94.324)), module, Zoxnoxious2203SSG::CH3_SQUARE_BUTTON_PARAM, Zoxnoxious2203SSG::CH3_SQUARE_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(92.961, 94.324)), module, Zoxnoxious2203SSG::CH3_NOISE_BUTTON_PARAM, Zoxnoxious2203SSG::CH3_NOISE_BUTTON_LIGHT));
    addParam(createLightParamCentered<ZPushButtonMediumStatefulLightLatch<SmallSimpleLight<ZoxAmberLight>>>(mm2px(Vec(79.64, 107.466)), module, Zoxnoxious2203SSG::CH3_ENV_BUTTON_PARAM, Zoxnoxious2203SSG::CH3_ENV_BUTTON_LIGHT));


    addParam(createParamCentered<ZoxMediumKnob>(mm2px(Vec(14.0, 60.654)), module, Zoxnoxious2203SSG::NOISE_FREQ_KNOB_PARAM));
    addParam(createParamCentered<ZoxMediumKnob>(mm2px(Vec(42.487, 60.654)), module, Zoxnoxious2203SSG::ENV_PERIOD_KNOB_PARAM));
    addParam(createParamCentered<ZoxMediumKnob>(mm2px(Vec(42.487, 83.374)), module, Zoxnoxious2203SSG::ENV_RELEASE_KNOB_PARAM));

    addInput(createInputCentered<BNCPort>(mm2px(Vec(14.0, 38.677)), module, Zoxnoxious2203SSG::FREQ_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(92.961, 35.491)), module, Zoxnoxious2203SSG::CH1_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(56.6, 60.654)), module, Zoxnoxious2203SSG::ENV_PERIOD_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(14.0, 74.654)), module, Zoxnoxious2203SSG::NOISE_FREQ_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(92.961, 73.869)), module, Zoxnoxious2203SSG::CH2_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(56.6, 83.374)), module, Zoxnoxious2203SSG::ENV_RELEASE_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(42.916, 109.412)), module, Zoxnoxious2203SSG::ENV_TRIGGER_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(55.915, 109.412)), module, Zoxnoxious2203SSG::ENV_GATE_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(92.961, 107.466)), module, Zoxnoxious2203SSG::CH3_LEVEL_INPUT));

    addChild(createLightCentered<SmallLight<RedLight>>(mm2px(Vec(22.145, 33.677)), module, Zoxnoxious2203SSG::FREQ_CLIP_LIGHT));
    addChild(createLightCentered<SmallLight<RedGreenBlueLight>>(mm2px(Vec(3.468, 121.665)), module, Zoxnoxious2203SSG::COM_STATUS_LIGHT));

    output1TextField = createWidget<CardTextDisplay>(mm2px(Vec(4.582, 109.05)));
    output1TextField->setNumChars(11);
    output1TextField->box.size = (mm2px(Vec(19.0, 3.236)));
    output1TextField->setText(module ? &module->output1NameString : NULL);
    addChild(output1TextField);

    output2TextField = createWidget<CardTextDisplay>(mm2px(Vec(4.582, 94.259)));
    output2TextField->setNumChars(11);
    output2TextField->box.size = (mm2px(Vec(19.0, 3.236)));
    output2TextField->setText(module ? &module->output2NameString : NULL);
    addChild(output2TextField);

    auto* envelopeDisplay = createWidget<SsgEnvelopeDisplay>(mm2px(Vec(32.425, 16.389)));
    envelopeDisplay->box.size = mm2px(Vec(34.742, 13.223));
    envelopeDisplay->module = module;
    addChild(envelopeDisplay);
  }

  CardTextDisplay *output1TextField;
  CardTextDisplay *output2TextField;

};

} // namespace zox

Model* modelZoxnoxious2203SSG = createModel<zox::Zoxnoxious2203SSG, zox::Zoxnoxious2203SSGWidget>("Zoxnoxious2203");
