#include "plugin.hpp"
#include "modulehelpers.hpp"
#include "zcomponentlib.hpp"
#include "TurnsCountingKnob.hpp"
#include "Zoxnoxious2203.hpp"

namespace zox {


struct Zoxnoxious2203FMMulti : Module {
  enum ParamId {
    // parameter ordering is relevant!  calculations are based on order.
    // 3 consecutive parameters per channel
    CH1_FREQ_KNOB_PARAM,
    CH1_ALGORITHM_KNOB_PARAM,
    CH1_FEEDBACK_KNOB_PARAM,
    CH2_FREQ_KNOB_PARAM,
    CH2_ALGORITHM_KNOB_PARAM,
    CH2_FEEDBACK_KNOB_PARAM,
    CH3_FREQ_KNOB_PARAM,
    CH3_ALGORITHM_KNOB_PARAM,
    CH3_FEEDBACK_KNOB_PARAM,

    // Operator parameters: ordered by channel, operator, parameter.
    // Each channel has 4 operators, each with 10 consecutive parameters.
    // Ordering must be identical for every operator
    // getOperatorParamId() relies on this layout
    CH1_OP1_RATIO_KNOB_PARAM,
    CH1_OP1_DETUNE_KNOB_PARAM,
    CH1_OP1_LEVEL_KNOB_PARAM,
    CH1_OP1_ATTACK_RATE_KNOB_PARAM,
    CH1_OP1_DECAY_RATE_KNOB_PARAM,
    CH1_OP1_SUSTAIN_LEVEL_KNOB_PARAM,
    CH1_OP1_SUSTAIN_RATE_KNOB_PARAM,
    CH1_OP1_RELEASE_RATE_KNOB_PARAM,
    CH1_OP1_KEY_SCALE_KNOB_PARAM,
    CH1_OP1_ENV_MODE_KNOB_PARAM,
    CH1_OP2_RATIO_KNOB_PARAM,
    CH1_OP2_DETUNE_KNOB_PARAM,
    CH1_OP2_LEVEL_KNOB_PARAM,
    CH1_OP2_ATTACK_RATE_KNOB_PARAM,
    CH1_OP2_DECAY_RATE_KNOB_PARAM,
    CH1_OP2_SUSTAIN_LEVEL_KNOB_PARAM,
    CH1_OP2_SUSTAIN_RATE_KNOB_PARAM,
    CH1_OP2_RELEASE_RATE_KNOB_PARAM,
    CH1_OP2_KEY_SCALE_KNOB_PARAM,
    CH1_OP2_ENV_MODE_KNOB_PARAM,
    CH1_OP3_RATIO_KNOB_PARAM,
    CH1_OP3_DETUNE_KNOB_PARAM,
    CH1_OP3_LEVEL_KNOB_PARAM,
    CH1_OP3_ATTACK_RATE_KNOB_PARAM,
    CH1_OP3_DECAY_RATE_KNOB_PARAM,
    CH1_OP3_SUSTAIN_LEVEL_KNOB_PARAM,
    CH1_OP3_SUSTAIN_RATE_KNOB_PARAM,
    CH1_OP3_RELEASE_RATE_KNOB_PARAM,
    CH1_OP3_KEY_SCALE_KNOB_PARAM,
    CH1_OP3_ENV_MODE_KNOB_PARAM,
    CH1_OP4_RATIO_KNOB_PARAM,
    CH1_OP4_DETUNE_KNOB_PARAM,
    CH1_OP4_LEVEL_KNOB_PARAM,
    CH1_OP4_ATTACK_RATE_KNOB_PARAM,
    CH1_OP4_DECAY_RATE_KNOB_PARAM,
    CH1_OP4_SUSTAIN_LEVEL_KNOB_PARAM,
    CH1_OP4_SUSTAIN_RATE_KNOB_PARAM,
    CH1_OP4_RELEASE_RATE_KNOB_PARAM,
    CH1_OP4_KEY_SCALE_KNOB_PARAM,
    CH1_OP4_ENV_MODE_KNOB_PARAM,
    CH2_OP1_RATIO_KNOB_PARAM,
    CH2_OP1_DETUNE_KNOB_PARAM,
    CH2_OP1_LEVEL_KNOB_PARAM,
    CH2_OP1_ATTACK_RATE_KNOB_PARAM,
    CH2_OP1_DECAY_RATE_KNOB_PARAM,
    CH2_OP1_SUSTAIN_LEVEL_KNOB_PARAM,
    CH2_OP1_SUSTAIN_RATE_KNOB_PARAM,
    CH2_OP1_RELEASE_RATE_KNOB_PARAM,
    CH2_OP1_KEY_SCALE_KNOB_PARAM,
    CH2_OP1_ENV_MODE_KNOB_PARAM,
    CH2_OP2_RATIO_KNOB_PARAM,
    CH2_OP2_DETUNE_KNOB_PARAM,
    CH2_OP2_LEVEL_KNOB_PARAM,
    CH2_OP2_ATTACK_RATE_KNOB_PARAM,
    CH2_OP2_DECAY_RATE_KNOB_PARAM,
    CH2_OP2_SUSTAIN_LEVEL_KNOB_PARAM,
    CH2_OP2_SUSTAIN_RATE_KNOB_PARAM,
    CH2_OP2_RELEASE_RATE_KNOB_PARAM,
    CH2_OP2_KEY_SCALE_KNOB_PARAM,
    CH2_OP2_ENV_MODE_KNOB_PARAM,
    CH2_OP3_RATIO_KNOB_PARAM,
    CH2_OP3_DETUNE_KNOB_PARAM,
    CH2_OP3_LEVEL_KNOB_PARAM,
    CH2_OP3_ATTACK_RATE_KNOB_PARAM,
    CH2_OP3_DECAY_RATE_KNOB_PARAM,
    CH2_OP3_SUSTAIN_LEVEL_KNOB_PARAM,
    CH2_OP3_SUSTAIN_RATE_KNOB_PARAM,
    CH2_OP3_RELEASE_RATE_KNOB_PARAM,
    CH2_OP3_KEY_SCALE_KNOB_PARAM,
    CH2_OP3_ENV_MODE_KNOB_PARAM,
    CH2_OP4_RATIO_KNOB_PARAM,
    CH2_OP4_DETUNE_KNOB_PARAM,
    CH2_OP4_LEVEL_KNOB_PARAM,
    CH2_OP4_ATTACK_RATE_KNOB_PARAM,
    CH2_OP4_DECAY_RATE_KNOB_PARAM,
    CH2_OP4_SUSTAIN_LEVEL_KNOB_PARAM,
    CH2_OP4_SUSTAIN_RATE_KNOB_PARAM,
    CH2_OP4_RELEASE_RATE_KNOB_PARAM,
    CH2_OP4_KEY_SCALE_KNOB_PARAM,
    CH2_OP4_ENV_MODE_KNOB_PARAM,
    CH3_OP1_RATIO_KNOB_PARAM,
    CH3_OP1_DETUNE_KNOB_PARAM,
    CH3_OP1_LEVEL_KNOB_PARAM,
    CH3_OP1_ATTACK_RATE_KNOB_PARAM,
    CH3_OP1_DECAY_RATE_KNOB_PARAM,
    CH3_OP1_SUSTAIN_LEVEL_KNOB_PARAM,
    CH3_OP1_SUSTAIN_RATE_KNOB_PARAM,
    CH3_OP1_RELEASE_RATE_KNOB_PARAM,
    CH3_OP1_KEY_SCALE_KNOB_PARAM,
    CH3_OP1_ENV_MODE_KNOB_PARAM,
    CH3_OP2_RATIO_KNOB_PARAM,
    CH3_OP2_DETUNE_KNOB_PARAM,
    CH3_OP2_LEVEL_KNOB_PARAM,
    CH3_OP2_ATTACK_RATE_KNOB_PARAM,
    CH3_OP2_DECAY_RATE_KNOB_PARAM,
    CH3_OP2_SUSTAIN_LEVEL_KNOB_PARAM,
    CH3_OP2_SUSTAIN_RATE_KNOB_PARAM,
    CH3_OP2_RELEASE_RATE_KNOB_PARAM,
    CH3_OP2_KEY_SCALE_KNOB_PARAM,
    CH3_OP2_ENV_MODE_KNOB_PARAM,
    CH3_OP3_RATIO_KNOB_PARAM,
    CH3_OP3_DETUNE_KNOB_PARAM,
    CH3_OP3_LEVEL_KNOB_PARAM,
    CH3_OP3_ATTACK_RATE_KNOB_PARAM,
    CH3_OP3_DECAY_RATE_KNOB_PARAM,
    CH3_OP3_SUSTAIN_LEVEL_KNOB_PARAM,
    CH3_OP3_SUSTAIN_RATE_KNOB_PARAM,
    CH3_OP3_RELEASE_RATE_KNOB_PARAM,
    CH3_OP3_KEY_SCALE_KNOB_PARAM,
    CH3_OP3_ENV_MODE_KNOB_PARAM,
    CH3_OP4_RATIO_KNOB_PARAM,
    CH3_OP4_DETUNE_KNOB_PARAM,
    CH3_OP4_LEVEL_KNOB_PARAM,
    CH3_OP4_ATTACK_RATE_KNOB_PARAM,
    CH3_OP4_DECAY_RATE_KNOB_PARAM,
    CH3_OP4_SUSTAIN_LEVEL_KNOB_PARAM,
    CH3_OP4_SUSTAIN_RATE_KNOB_PARAM,
    CH3_OP4_RELEASE_RATE_KNOB_PARAM,
    CH3_OP4_KEY_SCALE_KNOB_PARAM,
    CH3_OP4_ENV_MODE_KNOB_PARAM,
    PARAMS_LEN
  };
  // InputIds are arranged as contiguous blocks per channel.  Do not mess with that.
  enum InputId {
    CH1_FREQ_INPUT,
    CH1_GATE_POLY_INPUT,
    CH1_FEEDBACK_INPUT,
    CH1_DETUNE_POLY_INPUT,
    CH1_MULT_POLY_INPUT,
    CH1_OP1_LEVEL_INPUT,
    CH1_OP2_LEVEL_INPUT,
    CH1_OP3_LEVEL_INPUT,
    CH1_OP4_LEVEL_INPUT,

    CH2_FREQ_INPUT,
    CH2_GATE_POLY_INPUT,
    CH2_FEEDBACK_INPUT,
    CH2_DETUNE_POLY_INPUT,
    CH2_MULT_POLY_INPUT,
    CH2_OP1_LEVEL_INPUT,
    CH2_OP2_LEVEL_INPUT,
    CH2_OP3_LEVEL_INPUT,
    CH2_OP4_LEVEL_INPUT,

    CH3_FREQ_INPUT,
    CH3_GATE_POLY_INPUT,
    CH3_FEEDBACK_INPUT,
    CH3_DETUNE_POLY_INPUT,
    CH3_MULT_POLY_INPUT,
    CH3_OP1_LEVEL_INPUT,
    CH3_OP2_LEVEL_INPUT,
    CH3_OP3_LEVEL_INPUT,
    CH3_OP4_LEVEL_INPUT,
    INPUTS_LEN
  };
  enum OutputId {
    OUTPUTS_LEN
  };
  enum LightId {
    CH1_FREQ_CLIP_LIGHT,
    CH2_FREQ_CLIP_LIGHT,
    CH3_FREQ_CLIP_LIGHT,
    COM_STATUS_LIGHT,
    LIGHTS_LEN
  };


  // Rely on enum ordering to produce strides
  static constexpr int CH_PARAMS_LEN = CH2_FREQ_KNOB_PARAM - CH1_FREQ_KNOB_PARAM;
  static constexpr int OP_PARAMS_LEN = CH1_OP2_RATIO_KNOB_PARAM - CH1_OP1_RATIO_KNOB_PARAM;
  static constexpr int CH_INPUTS_LEN = CH2_FREQ_INPUT - CH1_FREQ_INPUT;

  static constexpr int getChannelParamId(int channel, ParamId ch1ParamId) {
    return ch1ParamId + channel * CH_PARAMS_LEN;
  }

  static constexpr int getOperatorParamId(int channel, int op, ParamId ch1Op1ParamId) {
    return ch1Op1ParamId + (channel * YM2203_NUM_OPERATORS + op) * OP_PARAMS_LEN;
  }

  static constexpr int getChannelInputId(int channel, InputId ch1InputId) {
    return ch1InputId + channel * CH_INPUTS_LEN;
  }
  static constexpr int getChannelFreqClipLightId(int channel) {
    return CH1_FREQ_CLIP_LIGHT + channel;
  }

  static_assert(CH3_FREQ_KNOB_PARAM - CH2_FREQ_KNOB_PARAM == CH_PARAMS_LEN,
                "Inconsistent channel parameter stride");
  static_assert(CH1_OP3_RATIO_KNOB_PARAM - CH1_OP2_RATIO_KNOB_PARAM == OP_PARAMS_LEN,
                "Inconsistent operator parameter stride");
  static_assert(CH2_OP1_RATIO_KNOB_PARAM - CH1_OP1_RATIO_KNOB_PARAM ==
                YM2203_NUM_OPERATORS * OP_PARAMS_LEN,
                "Inconsistent channel operator stride");
  static_assert(CH3_FREQ_INPUT - CH2_FREQ_INPUT == CH_INPUTS_LEN,
                "Inconsistent channel input stride");

  // snapshot the registers and send it over the expander interface
  // at the clock divider rate.
  Z2203FmMessage fmSnapshot;
  Z2203HardwareMessage hardwareMessages[2];

  // operators that have established an initial gate state
  uint8_t initializedGates[YM2203_NUM_CHANNELS]{};


  Zoxnoxious2203FMMulti() {
    config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

    configParam(CH1_FREQ_KNOB_PARAM, 0.f, 1.f, 0.5f, "Ch1 Frequency", " V", 0.f, 8.f);
    configParam(CH1_ALGORITHM_KNOB_PARAM, 0.f, 7.f, 7.f, "Ch1 Algorithm");
    paramQuantities[CH1_ALGORITHM_KNOB_PARAM]->snapEnabled = true;
    configParam(CH1_FEEDBACK_KNOB_PARAM, 0.f, 7.f, 0.f, "Ch1 Feedback");
    paramQuantities[CH1_FEEDBACK_KNOB_PARAM]->snapEnabled = true;

    configParam(CH2_FREQ_KNOB_PARAM, 0.f, 1.f, 0.5f, "Ch2 Frequency", " V", 0.f, 8.f);
    configParam(CH2_ALGORITHM_KNOB_PARAM, 0.f, 7.f, 0.f, "Ch2 Algorithm");
    paramQuantities[CH2_ALGORITHM_KNOB_PARAM]->snapEnabled = true;
    configParam(CH2_FEEDBACK_KNOB_PARAM, 0.f, 7.f, 0.f, "Ch2 Feedback");
    paramQuantities[CH2_FEEDBACK_KNOB_PARAM]->snapEnabled = true;

    configParam(CH3_FREQ_KNOB_PARAM, 0.f, 1.f, 0.5f, "Ch3 Frequency", " V", 0.f, 8.f);
    configParam(CH3_ALGORITHM_KNOB_PARAM, 0.f, 7.f, 0.f, "Ch3 Algorithm");
    paramQuantities[CH3_ALGORITHM_KNOB_PARAM]->snapEnabled = true;
    configParam(CH3_FEEDBACK_KNOB_PARAM, 0.f, 7.f, 0.f, "Ch3 Feedback");
    paramQuantities[CH3_FEEDBACK_KNOB_PARAM]->snapEnabled = true;

    // Configure all FM operator parameters
    for (int channel = 0; channel < YM2203_NUM_CHANNELS; ++channel) {
      for (int op = 0; op < YM2203_NUM_OPERATORS; ++op) {
        configOperatorParams(channel, op);
      }
    }

    configInput(CH1_FREQ_INPUT, "CH1 Frequency");
    configInput(CH1_GATE_POLY_INPUT, "CH1 Gate");
    configInput(CH1_FEEDBACK_INPUT, "CH1 Feedback");
    configInput(CH1_DETUNE_POLY_INPUT, "CH1 Detune poly-4");
    configInput(CH1_MULT_POLY_INPUT, "CH1 Ratio poly-4");
    configInput(CH1_OP1_LEVEL_INPUT, "CH1 OP1 Level");
    configInput(CH1_OP2_LEVEL_INPUT, "CH1 OP2 Level");
    configInput(CH1_OP3_LEVEL_INPUT, "CH1 OP3 Level");
    configInput(CH1_OP4_LEVEL_INPUT, "CH1 OP4 Level");

    configInput(CH2_FREQ_INPUT, "CH2 Frequency");
    configInput(CH2_GATE_POLY_INPUT, "CH2 Gate");
    configInput(CH2_FEEDBACK_INPUT, "CH2 Feedback");
    configInput(CH2_DETUNE_POLY_INPUT, "CH2 Detune poly-4");
    configInput(CH2_MULT_POLY_INPUT, "CH2 Ratio poly-4");
    configInput(CH2_OP1_LEVEL_INPUT, "CH2 OP1 Level");
    configInput(CH2_OP2_LEVEL_INPUT, "CH2 OP2 Level");
    configInput(CH2_OP3_LEVEL_INPUT, "CH2 OP3 Level");
    configInput(CH2_OP4_LEVEL_INPUT, "CH2 OP4 Level");

    configInput(CH3_FREQ_INPUT, "CH3 Frequency");
    configInput(CH3_GATE_POLY_INPUT, "CH3 Gate");
    configInput(CH3_FEEDBACK_INPUT, "CH3 Feedback");
    configInput(CH3_DETUNE_POLY_INPUT, "CH3 Detune poly-4");
    configInput(CH3_MULT_POLY_INPUT, "CH3 Ratio poly-4");
    configInput(CH3_OP1_LEVEL_INPUT, "CH3 OP1 Level");
    configInput(CH3_OP2_LEVEL_INPUT, "CH3 OP2 Level");
    configInput(CH3_OP3_LEVEL_INPUT, "CH3 OP3 Level");
    configInput(CH3_OP4_LEVEL_INPUT, "CH3 OP4 Level");

    leftExpander.producerMessage = &hardwareMessages[0];
    leftExpander.consumerMessage = &hardwareMessages[1];
  }

  void process(const ProcessArgs& args) override {

    for (int channel = 0; channel < YM2203_NUM_CHANNELS; ++channel) {
      // any channel related audio processing goes here
      processOperatorGates(channel);
    }

    if (!isSsgExpanderPresent()) {
      return;
    }

    const auto* fromHardware = static_cast<const Z2203HardwareMessage*>(
      leftExpander.consumerMessage);

    // the SSG expander publshes when it will next provide the hardware
    // with register state.  Since this is published from the FM module to
    // SSG via expander, send it one frame early.
    if (args.frame + 1 != fromHardware->nextPullMidiFrame) {
      return;
    }

    // build all the registers
    for (int channel = 0; channel < YM2203_NUM_CHANNELS; ++channel) {
      buildAlgorithmFeedbackRegister(channel);
      buildFrequencyRegisters(channel);

      for (int op = 0; op < YM2203_NUM_OPERATORS; ++op) {
        buildDetuneMultipleRegister(channel, op);
        buildTotalLevelRegister(channel, op);
        buildKeyScaleAttackRegister(channel, op);
        buildDecayRateRegister(channel, op);
        buildSustainRateRegister(channel, op);
        buildSustainLevelReleaseRegister(channel, op);
        buildSsgEgRegister(channel, op);
      }

    }

    // copy state and message flip
    fmSnapshot.valid = true;
    publishFmState();
  }

  void onExpanderChange(const ExpanderChangeEvent& e) override {
    if (e.side != 0) {
      return;
    }

    // discard any schedule supplied by the previous SSG module
    for (auto& message : hardwareMessages) {
      message.nextPullMidiFrame = -1;
    }
  }

  void copyChannel(int sourceCh, int destCh) {
    // setup Undo for the copy of all params
    auto* action = new history::ComplexAction;
    action->name = string::f("copy FM channel %d to %d",
                             sourceCh + 1, destCh + 1);

    // Record the destination parameter's original and replacement values.
    auto addChange = [this, action](int src, int dst) {
      const float before = params[dst].getValue();
      const float after = params[src].getValue();

      if (before == after) {
        return;
      }

      auto* change = new history::ParamChange;
      change->moduleId = getId();
      change->paramId = dst;
      change->oldValue = before;
      change->newValue = after;

      action->push(change);
    };

    // copy channel parameters, skip frequency so it can vary by channel
    for (int i = CH1_ALGORITHM_KNOB_PARAM; i <= CH1_FEEDBACK_KNOB_PARAM; ++i) {
      const auto param = static_cast<ParamId>(i);

      addChange(getChannelParamId(sourceCh, param),
                getChannelParamId(destCh, param));
    }

    // all operator parameters are copied
    for (int op = 0; op < YM2203_NUM_OPERATORS; ++op) {
      for (int i = 0; i < OP_PARAMS_LEN; ++i) {
        const auto param = static_cast<ParamId>(CH1_OP1_RATIO_KNOB_PARAM + i);

        addChange(getOperatorParamId(sourceCh, op, param),
                  getOperatorParamId(destCh, op, param));
      }
    }

    // avoid an empty undo history entry
    if (action->isEmpty()) {
      delete action;
      return;
    }

    // apply the parameter changes and register the undoable operation
    action->redo();
    APP->history->push(action);
  }


private:
  // helper functions for configuring parameters
  void configSteppedParam(int paramId,
                          float minValue,
                          float maxValue,
                          float defaultValue,
                          const std::string& name) {
    configParam(paramId, minValue, maxValue, defaultValue, name);
    paramQuantities[paramId]->snapEnabled = true;
  }

  void configOperatorParams(int channel, int op)  {
    const std::string prefix = "CH" + std::to_string(channel + 1) +
      " OP" + std::to_string(op + 1) + " ";

    configSwitch(getOperatorParamId(channel, op, CH1_OP1_RATIO_KNOB_PARAM),
                 0.f, 15.f, 1.f, prefix + "Ratio",
                 {
                   "0.5x", "1x", "2x", "3x",
                   "4x",   "5x", "6x", "7x",
                   "8x",   "9x", "10x", "11x",
                   "12x",  "13x", "14x", "15x"
                 });

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_DETUNE_KNOB_PARAM),
                       -3.f, 3.f, 0.f, prefix + "Detune");

    // OP4 (op==3) is a carrier in every algorithm.
    // Default to a single audible operator per channel.
    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_LEVEL_KNOB_PARAM),
                       0.f, 127.f, op == 3 ? 127.f : 0.f, prefix + "Level");

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_ATTACK_RATE_KNOB_PARAM),
                       0.f, 31.f, 31.f, prefix + "Attack Rate");

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_DECAY_RATE_KNOB_PARAM),
                       0.f, 31.f, 0.f, prefix + "Decay Rate");

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_SUSTAIN_LEVEL_KNOB_PARAM),
                       0.f, 15.f, 15.f, prefix + "Sustain Level");

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_SUSTAIN_RATE_KNOB_PARAM),
                       0.f, 31.f, 0.f, prefix + "Sustain Rate");

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_RELEASE_RATE_KNOB_PARAM),
                       0.f, 15.f, 8.f, prefix + "Release Rate");

    configSteppedParam(getOperatorParamId(channel, op, CH1_OP1_KEY_SCALE_KNOB_PARAM),
                       0.f, 3.f, 0.f, prefix + "Key Scale");

    configSwitch(getOperatorParamId(channel, op, CH1_OP1_ENV_MODE_KNOB_PARAM),
                 0.f, 8.f, 0.f, prefix + "Envelope Mode",
                 {
                   "Normal",
                   "Repeat decay",
                   "Decay, hold low",
                   "Triangle, decay first",
                   "Decay, hold high",
                   "Repeat rise",
                   "Rise, hold high",
                   "Triangle, rise first",
                   "Rise, hold low"
                 });

  }


  // slightly misnamed-- but choose to only build and send registers if the approp module is adjacent
  bool isSsgExpanderPresent() const {
    return leftExpander.module && leftExpander.module->model == modelZoxnoxious2203SSG;
  }

  void setFmRegister(uint8_t address, uint8_t value) {
    fmSnapshot.registers[address] = value;
    fmSnapshot.validRegisters.set(address);
  }


  void publishFmState() {
    auto* toSsg = static_cast<Z2203FmMessage*>(leftExpander.module->rightExpander.producerMessage);
    *toSsg = fmSnapshot;
    leftExpander.module->rightExpander.requestMessageFlip();
  }


  // note on/off handling: gates.
  // behavior: using a polyvoltage user should be able to trigger individual
  // operators.  A mono voltage applies to all operators.
  // keyMask per channel set to which operators have a gate signal set.
  // This is not intended to be YM2203 register format, just which operators are set.
  void processOperatorGates(int channel) {
    auto& gateInput = inputs[getChannelInputId(channel, CH1_GATE_POLY_INPUT)];

    // read all four operator gates, replicating monophonic inputs
    const auto volts = gateInput.getPolyVoltageSimd<simd::float_4>(0);

    // schmitt trigger thresholds, one bit per operator
    const uint8_t high = simd::movemask(volts >= 1.f);
    const uint8_t low = simd::movemask(volts <= 0.1f);

    // preserve the previous state within the hysteresis band
    const uint8_t previous = fmSnapshot.keyMasks[channel];
    const uint8_t current = high | (previous & ~low);

    // ignore transitions establishing an operator's initial state
    const uint8_t changed = (previous ^ current) & initializedGates[channel];

    initializedGates[channel] |= high | low;
    fmSnapshot.keyMasks[channel] = current;

    // typical case: most audio samples contain no gate transitions.
    if (!changed) {
      return;
    }

    // Record both rising and falling edges.
    for (int op = 0; op < YM2203_NUM_OPERATORS; ++op) {
      if (changed & (1u << op)) {
        ++fmSnapshot.keyTransitionCounts[channel][op];
      }
    }
  }


  // Register builds
  void buildAlgorithmFeedbackRegister(int channel) {
    //  0xB0 range
    const uint8_t algorithm =
      static_cast<uint8_t>(params[
                             getChannelParamId(channel, CH1_ALGORITHM_KNOB_PARAM)].getValue());
    const float feedbackBias =
      params[getChannelParamId(channel, CH1_FEEDBACK_KNOB_PARAM)].getValue();
    const float feedbackCV =
      inputs[getChannelInputId(channel, CH1_FEEDBACK_INPUT)].getVoltage();

    const uint8_t feedback = static_cast<uint8_t>(
      std::round(clamp(feedbackBias + feedbackCV * 0.7f, 0.f, 7.f)));

    const uint8_t address = 0xB0 + channel;
    const uint8_t value = ((feedback & 0x07) << 3) | (algorithm & 0x07);
    setFmRegister(address, value);
  }


  // YM2203 FM frequency calculation
  //
  // The FM engine advances once every 72 master clock cycles
  // (prescaler of 6 selected by register 0x2D, 12 operator time slots).
  // One complete waveform cycle spans 2^20 phase accumulator units.
  //
  // frequency = (masterClock / 72) * FNUM * 2^(BLOCK-1) / 2^20
  //
  // Rearrange to calculate FNUM from the requested frequency in Hz,
  // this scales frequency in Hz to FNUM at block 1
  static constexpr float fmFrequencyScale = 72.f * 1048576.f / ym2203MasterClockHz;
  // register field width constraints:
  static constexpr int fmMaxFNumber = 2047;
  static constexpr int fmMaxBlock = 7;

  // convert frequency in Hz to the YM2203's packed BLOCK and FNUM fields
  uint16_t calculateFmFrequency(float frequency) {
    // Start at block 0 and maximize F-number resolution.
    float fNumber = frequency * fmFrequencyScale * 2.f;
    int block = 0;

    // search for lowest block number that can represent the given frequency:
    // maximize F-number resolution and minimize pitch quantization error
    while (fNumber >= fmMaxFNumber + 0.5f && block < fmMaxBlock) {
      fNumber *= 0.5f;
      ++block;
    }

    // clamp to the hardware limits before rounding to an integer:
    // pack BLOCK into bits 13-11 and FNUM into bits 10-0
    const uint16_t roundedFNumber = static_cast<uint16_t>(
      std::round(clamp(fNumber, 0.f, static_cast<float>(fmMaxFNumber))));

    return static_cast<uint16_t>((block << 11) | roundedFNumber);
  }

  // convert Rack pitch controls to the YM2203 channel frequency registers
  void buildFrequencyRegisters(int channel) {
    bool clipped = false;

    // frequency based on Rack's C4 pitch reference
    const float frequency = calculateFrequencyHz(
      params[getChannelParamId(channel, CH1_FREQ_KNOB_PARAM)].getValue(),
      inputs[getChannelInputId(channel, CH1_FREQ_INPUT)].getVoltage(),
      clipped);


    const uint16_t packedFrequency = calculateFmFrequency(frequency);

    // YM2203 frequency register pair
    //   0xA4-0xA6: bits 5-3 = BLOCK, bits 2-0 = FNUM[10:8]
    //   0xA0-0xA2: bits 7-0 = FNUM[7:0]
    // The high byte must precede the low byte during hardware writes
    // Write sequencing is handled by the SSG module
    setFmRegister(0xA4 + channel, (packedFrequency >> 8) & 0x3F);
    setFmRegister(0xA0 + channel, packedFrequency & 0xFF);

    lights[getChannelFreqClipLightId(channel)].setBrightness(clipped ? 1.f : 0.f);
  }


  void buildDetuneMultipleRegister(int channel, int op) {
    const float detuneBias =
      params[getOperatorParamId(channel, op, CH1_OP1_DETUNE_KNOB_PARAM)].getValue();
    const float detuneCV =
      inputs[getChannelInputId(channel, CH1_DETUNE_POLY_INPUT)].getPolyVoltage(op);
    const int detune =
      static_cast<int>(std::round(clamp(detuneBias + detuneCV * 0.3f, -3.f, 3.f)));

    const float multipleBias =
      params[getOperatorParamId(channel, op, CH1_OP1_RATIO_KNOB_PARAM)].getValue();
    const float multipleCV =
      inputs[getChannelInputId(channel, CH1_MULT_POLY_INPUT)].getPolyVoltage(op);

    // Add CV to the ratio knob bias. 10V spans all 15 MULT steps
    const uint8_t multiple = static_cast<uint8_t>(
      std::round(clamp(multipleBias + multipleCV * 1.5f, 0.f, 15.f)));

    // DT uses sign-magnitude encoding. Bit 2 selects negative detune
    const uint8_t detuneValue = detune < 0 ? (0x04 | -detune) : detune;

    // DT/MULT: bits 6-4 = detune, bits 3-0 = frequency multiplier
    const uint8_t address = getOperatorRegisterAddress(0x30, channel, op);
    const uint8_t value = (detuneValue << 4) | (multiple & 0x0F);

    setFmRegister(address, value);
  }

  void buildTotalLevelRegister(int channel, int op) {
    const float levelBias =
      params[getOperatorParamId(channel, op, CH1_OP1_LEVEL_KNOB_PARAM)].getValue();
    const float levelCV =
      inputs[getChannelInputId(channel, CH1_OP1_LEVEL_INPUT) + op].getVoltage();
    // Add CV to the knob bias. 10V spans the full 7-bit level range.
    const uint8_t level =
      static_cast<uint8_t>(std::round(clamp(levelBias + levelCV * 12.7f, 0.f, 127.f)));

    // TL specifies attenuation. Reverse the level so higher means louder
    const uint8_t address = getOperatorRegisterAddress(0x40, channel, op);
    const uint8_t value = 127 - level;

    setFmRegister(address, value);
  }

  void buildKeyScaleAttackRegister(int channel, int op) {
    const uint8_t keyScale = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_KEY_SCALE_KNOB_PARAM)].getValue());

    const uint8_t attackRate = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_ATTACK_RATE_KNOB_PARAM)].getValue());

    // KS/AR: bits 7-6 = key scale, bits 4-0 = attack rate.
    const uint8_t address = getOperatorRegisterAddress(0x50, channel, op);
    const uint8_t value = ((keyScale & 0x03) << 6) | (attackRate & 0x1F);

    setFmRegister(address, value);
  }

  void buildDecayRateRegister(int channel, int op) {
    const uint8_t decayRate = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_DECAY_RATE_KNOB_PARAM)].getValue());

    // DR: bits 4-0 = decay rate.
    const uint8_t address = getOperatorRegisterAddress(0x60, channel, op);

    setFmRegister(address, decayRate & 0x1F);
  }

  void buildSustainRateRegister(int channel, int op) {
    const uint8_t sustainRate = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_SUSTAIN_RATE_KNOB_PARAM)].getValue());

    // SR: bits 4-0 = sustain rate.
    const uint8_t address = getOperatorRegisterAddress(0x70, channel, op);

    setFmRegister(address, sustainRate & 0x1F);
  }

  void buildSustainLevelReleaseRegister(int channel, int op) {
    const uint8_t sustainLevel = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_SUSTAIN_LEVEL_KNOB_PARAM)].getValue());

    const uint8_t releaseRate = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_RELEASE_RATE_KNOB_PARAM)].getValue());

    // SL specifies attenuation; reverse for conventional sustain level control
    const uint8_t sustainAttenuation = 15 - sustainLevel;

    // SL/RR: bits 7-4 = sustain level, bits 3-0 = release rate
    const uint8_t address = getOperatorRegisterAddress(0x80, channel, op);
    const uint8_t value = (sustainAttenuation << 4) | (releaseRate & 0x0F);

    setFmRegister(address, value);
  }

  void buildSsgEgRegister(int channel, int op) {
    const uint8_t envMode = static_cast<uint8_t>(
      params[getOperatorParamId(channel, op, CH1_OP1_ENV_MODE_KNOB_PARAM)].getValue());

    // SSG-EG: bit 3 = enable, bits 2-0 = envelope shape
    const uint8_t address = getOperatorRegisterAddress(0x90, channel, op);
    const uint8_t value = envMode == 0 ? 0 : 0x08 | (envMode - 1);

    setFmRegister(address, value);
  }

};



struct Zoxnoxious2203FMMultiWidget : ModuleWidget {
  Zoxnoxious2203FMMultiWidget(Zoxnoxious2203FMMulti* module) {
    setModule(module);

    // at high panel zoom the framebuffer craps out due to panel size.
    // Change viewportMargin to account for this.
    auto* panel = createPanel(asset::plugin(pluginInstance, "res/Zoxnoxious2203FMMulti.svg"));
    panel->fb->viewportMargin = math::Vec(30.f, 30.f);
    setPanel(panel);

    // throw in a couple extra screws for good measure ;)
    addChild(createWidget<ScrewSlottedKnurled>(Vec(RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(31 * RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(31 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(62 * RACK_GRID_WIDTH, 0)));
    addChild(createWidget<ScrewSlottedKnurled>(Vec(62 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));


    addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(11.098, 29.602)), module, Zoxnoxious2203FMMulti::CH1_FREQ_KNOB_PARAM));
    auto* knob1 = createParamCentered<TurnsCountingKnob>(
      mm2px(Vec(11.098, 30.602)),
      module,
      Zoxnoxious2203FMMulti::CH1_FREQ_KNOB_PARAM);
    knob1->setTurns(8);
    addParam(knob1);

    addParam(createParamCentered<ZoxLargeKnob>(mm2px(Vec(65.929, 30.5)), module, Zoxnoxious2203FMMulti::CH1_ALGORITHM_KNOB_PARAM));
    addParam(createParamCentered<ZoxMediumKnob>(mm2px(Vec(89.697, 29.691)), module, Zoxnoxious2203FMMulti::CH1_FEEDBACK_KNOB_PARAM));

    auto* knob2 = createParamCentered<TurnsCountingKnob>(
      mm2px(Vec(168.577, 30.602)),
      module,
      Zoxnoxious2203FMMulti::CH2_FREQ_KNOB_PARAM);
    knob2->setTurns(8);
    addParam(knob2);

    addParam(createParamCentered<ZoxLargeKnob>(mm2px(Vec(223.409, 30.5)), module, Zoxnoxious2203FMMulti::CH2_ALGORITHM_KNOB_PARAM));
    addParam(createParamCentered<ZoxMediumKnob>(mm2px(Vec(247.177, 29.691)), module, Zoxnoxious2203FMMulti::CH2_FEEDBACK_KNOB_PARAM));
    auto* knob3 = createParamCentered<TurnsCountingKnob>(
      mm2px(Vec(326.057, 30.602)),
      module,
      Zoxnoxious2203FMMulti::CH3_FREQ_KNOB_PARAM);
    knob3->setTurns(8);
    addParam(knob3);

    addParam(createParamCentered<ZoxLargeKnob>(mm2px(Vec(380.889, 30.5)), module, Zoxnoxious2203FMMulti::CH3_ALGORITHM_KNOB_PARAM));
    addParam(createParamCentered<ZoxMediumKnob>(mm2px(Vec(404.657, 29.691)), module, Zoxnoxious2203FMMulti::CH3_FEEDBACK_KNOB_PARAM));

    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(40.103, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(51.228, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(25.541, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(65.359, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(76.484, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(87.609, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(98.734, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(109.859, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(123.681, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(134.806, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(197.583, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(208.708, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(183.021, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(222.838, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(233.963, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(245.088, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(256.213, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(267.338, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(281.161, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(292.286, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(355.063, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(366.188, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(340.501, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(380.318, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(391.443, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(402.568, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(413.693, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(424.818, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(438.641, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(449.766, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(40.103, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(51.228, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(25.541, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(65.359, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(76.484, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(87.609, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(98.734, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(109.859, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(123.681, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(134.806, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(197.583, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(208.708, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(183.021, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(222.838, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(233.963, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(245.088, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(256.213, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(267.338, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(281.161, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(292.286, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(355.063, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(366.188, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(340.501, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(380.318, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(391.443, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(402.568, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(413.693, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(424.818, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(438.641, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(449.766, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(40.103, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(51.228, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(25.541, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(65.359, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(76.484, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(87.609, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(98.734, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(109.859, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(123.681, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(134.806, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(197.583, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(208.708, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(183.021, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(222.838, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(233.963, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(245.088, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(256.213, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(267.338, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(281.161, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(292.286, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(355.063, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(366.188, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(340.501, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(380.318, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(391.443, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(402.568, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(413.693, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(424.818, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(438.641, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(449.766, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(40.103, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(51.228, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(25.541, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(65.359, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(76.484, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(87.609, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(98.734, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(109.859, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(123.681, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(134.806, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(197.583, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(208.708, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(183.021, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(222.838, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(233.963, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(245.088, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(256.213, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(267.338, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(281.161, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(292.286, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_ENV_MODE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(355.063, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_RATIO_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(366.188, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_DETUNE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(340.501, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(380.318, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_ATTACK_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(391.443, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_DECAY_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(402.568, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_SUSTAIN_LEVEL_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(413.693, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_SUSTAIN_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(424.818, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_RELEASE_RATE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(438.641, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_KEY_SCALE_KNOB_PARAM));
    addParam(createParamCentered<ZoxTrimpot>(mm2px(Vec(449.766, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_ENV_MODE_KNOB_PARAM));

    addInput(createInputCentered<BNCPort>(mm2px(Vec(25.775, 29.5)), module, Zoxnoxious2203FMMulti::CH1_FREQ_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(42.914, 29.5)), module, Zoxnoxious2203FMMulti::CH1_GATE_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(103.079, 29.5)), module, Zoxnoxious2203FMMulti::CH1_FEEDBACK_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(120.227, 29.4)), module, Zoxnoxious2203FMMulti::CH1_DETUNE_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(140.774, 29.4)), module, Zoxnoxious2203FMMulti::CH1_MULT_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(183.254, 29.5)), module, Zoxnoxious2203FMMulti::CH2_FREQ_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(200.394, 29.5)), module, Zoxnoxious2203FMMulti::CH2_GATE_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(260.559, 29.5)), module, Zoxnoxious2203FMMulti::CH2_FEEDBACK_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(277.707, 29.4)), module, Zoxnoxious2203FMMulti::CH2_DETUNE_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(298.254, 29.4)), module, Zoxnoxious2203FMMulti::CH2_MULT_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(340.734, 29.5)), module, Zoxnoxious2203FMMulti::CH3_FREQ_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(357.873, 29.5)), module, Zoxnoxious2203FMMulti::CH3_GATE_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(418.039, 29.5)), module, Zoxnoxious2203FMMulti::CH3_FEEDBACK_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(435.187, 29.4)), module, Zoxnoxious2203FMMulti::CH3_DETUNE_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(455.734, 29.4)), module, Zoxnoxious2203FMMulti::CH3_MULT_POLY_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(15.98, 57.723)), module, Zoxnoxious2203FMMulti::CH1_OP1_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(173.46, 57.723)), module, Zoxnoxious2203FMMulti::CH2_OP1_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(330.94, 57.723)), module, Zoxnoxious2203FMMulti::CH3_OP1_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(15.98, 72.723)), module, Zoxnoxious2203FMMulti::CH1_OP2_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(173.46, 72.723)), module, Zoxnoxious2203FMMulti::CH2_OP2_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(330.94, 72.723)), module, Zoxnoxious2203FMMulti::CH3_OP2_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(15.98, 87.723)), module, Zoxnoxious2203FMMulti::CH1_OP3_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(173.46, 87.723)), module, Zoxnoxious2203FMMulti::CH2_OP3_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(330.94, 87.723)), module, Zoxnoxious2203FMMulti::CH3_OP3_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(15.98, 102.723)), module, Zoxnoxious2203FMMulti::CH1_OP4_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(173.46, 102.723)), module, Zoxnoxious2203FMMulti::CH2_OP4_LEVEL_INPUT));
    addInput(createInputCentered<BNCPort>(mm2px(Vec(330.94, 102.723)), module, Zoxnoxious2203FMMulti::CH3_OP4_LEVEL_INPUT));

    addChild(createLightCentered<SmallLight<RedLight>>(mm2px(Vec(19.242, 38.602)), module, Zoxnoxious2203FMMulti::CH1_FREQ_CLIP_LIGHT));
    addChild(createLightCentered<SmallLight<RedLight>>(mm2px(Vec(176.722, 38.602)), module, Zoxnoxious2203FMMulti::CH2_FREQ_CLIP_LIGHT));
    addChild(createLightCentered<SmallLight<RedLight>>(mm2px(Vec(334.202, 38.602)), module, Zoxnoxious2203FMMulti::CH3_FREQ_CLIP_LIGHT));
    addChild(createLightCentered<SmallLight<RedLight>>(mm2px(Vec(3.468, 121.665)), module, Zoxnoxious2203FMMulti::COM_STATUS_LIGHT));

    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(142.101, 55.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(299.581, 55.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(457.061, 55.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(142.101, 70.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(299.581, 70.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(457.061, 70.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(142.101, 85.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(299.581, 85.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(457.061, 85.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(142.101, 100.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(299.581, 100.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(457.061, 100.723))));
    // mm2px(Vec(11.0, 4.0))
    addChild(createWidget<Widget>(mm2px(Vec(457.061, 100.723))));
    // mm2px(Vec(18.0, 3.637))
    addChild(createWidget<Widget>(mm2px(Vec(236.485, 112.682))));
  }

  void appendContextMenu(Menu* menu) override {
    Zoxnoxious2203FMMulti* module = getModule<Zoxnoxious2203FMMulti>();
    if (!module) {
      return;
    }

    menu->addChild(new MenuSeparator);
    menu->addChild(createSubmenuItem("Copy Channel", "",
        [=](Menu* menu) {
          menu->addChild(createMenuItem("1 -> 2", "",
                                        [=]() { module->copyChannel(0, 1); }));
          menu->addChild(createMenuItem("1 -> 3", "",
                                        [=]() { module->copyChannel(0, 2); }));
          menu->addChild(createMenuItem("2 -> 1", "",
                                        [=]() { module->copyChannel(1, 0); }));
          menu->addChild(createMenuItem("2 -> 3", "",
                                        [=]() { module->copyChannel(1, 2); }));
          menu->addChild(createMenuItem("3 -> 1", "",
                                        [=]() { module->copyChannel(2, 0); }));
          menu->addChild(createMenuItem("3 -> 2", "",
                                        [=]() { module->copyChannel(2, 1); }));
        }));
  }

};

} // namespace zox

Model* modelZoxnoxious2203FMMulti = createModel<zox::Zoxnoxious2203FMMulti, zox::Zoxnoxious2203FMMultiWidget>("Zoxnoxious2203FMMulti");
