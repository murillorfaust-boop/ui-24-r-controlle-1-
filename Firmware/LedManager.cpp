#include "LedManager.h"

void LedManager::begin() {
  shift_.begin();

  for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
    leds_[index] = LedState{};
  }

  runningActive_ = false;
  runningIndex_ = 0;
  runningStepMs_ = Config::Leds::kRunningStepMs;
  runningLastStepMs_ = millis();
  initialized_ = true;
  allOff();
}

void LedManager::on(Types::LedId id) {
  if (!isValid(id)) {
    return;
  }

  stopRunning();
  LedState& led = state(id);
  led.mode = Types::LedMode::kOn;
  led.baseOn = true;
  led.outputOn = true;
  led.durationMs = 0;
  setLedOutput(id, true);
}

void LedManager::off(Types::LedId id) {
  if (!isValid(id)) {
    return;
  }

  stopRunning();
  LedState& led = state(id);
  led.mode = Types::LedMode::kOff;
  led.baseOn = false;
  led.outputOn = false;
  led.durationMs = 0;
  setLedOutput(id, false);
}

void LedManager::toggle(Types::LedId id) {
  if (!isValid(id)) {
    return;
  }

  isOn(id) ? off(id) : on(id);
}

void LedManager::blink(Types::LedId id, uint32_t intervalMs) {
  if (!isValid(id)) {
    return;
  }

  stopRunning();
  const uint32_t nowMs = millis();
  LedState& led = state(id);
  led.mode = Types::LedMode::kBlink;
  led.intervalMs = intervalMs == 0 ? Config::Leds::kDefaultBlinkIntervalMs
                                   : intervalMs;
  led.durationMs = 0;
  led.startedAtMs = nowMs;
  led.lastToggleMs = nowMs;
  led.outputOn = true;
  setLedOutput(id, true);
}

void LedManager::flash(Types::LedId id, uint32_t durationMs) {
  if (!isValid(id)) {
    return;
  }

  stopRunning();
  const uint32_t nowMs = millis();
  LedState& led = state(id);
  led.mode = Types::LedMode::kFlash;
  led.durationMs = durationMs == 0 ? Config::Leds::kDefaultFlashDurationMs
                                   : durationMs;
  led.startedAtMs = nowMs;
  led.lastToggleMs = nowMs;
  led.outputOn = true;
  setLedOutput(id, true);
}

void LedManager::heartbeat(Types::LedId id) {
  if (!isValid(id)) {
    return;
  }

  stopRunning();
  const uint32_t nowMs = millis();
  LedState& led = state(id);
  led.mode = Types::LedMode::kHeartbeat;
  led.startedAtMs = nowMs;
  led.lastToggleMs = nowMs;
  led.durationMs = 0;
  led.outputOn = true;
  setLedOutput(id, true);
}

void LedManager::running(uint32_t stepMs) {
  const uint32_t nowMs = millis();

  runningActive_ = true;
  runningIndex_ = 0;
  runningStepMs_ = stepMs == 0 ? Config::Leds::kRunningStepMs : stepMs;
  runningLastStepMs_ = nowMs;

  for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
    LedState& led = leds_[index];
    led.mode = Types::LedMode::kRunning;
    led.outputOn = index == runningIndex_;
    applyLedOutput(static_cast<Types::LedId>(index));
  }
}

void LedManager::allOn() {
  stopRunning();

  for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
    LedState& led = leds_[index];
    led.mode = Types::LedMode::kOn;
    led.baseOn = true;
    led.outputOn = true;
  }

  shift_.setAll();
  shift_.update();
}

void LedManager::allOff() {
  stopRunning();

  for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
    LedState& led = leds_[index];
    led.mode = Types::LedMode::kOff;
    led.baseOn = false;
    led.outputOn = false;
  }

  shift_.clear();
  shift_.update();
}

void LedManager::update() {
  if (!initialized_) {
    begin();
  }

  const uint32_t nowMs = millis();

  if (runningActive_) {
    updateRunning(nowMs);
  } else {
    for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
      const Types::LedId id = static_cast<Types::LedId>(index);

      switch (leds_[index].mode) {
        case Types::LedMode::kBlink:
          updateBlink(id, nowMs);
          break;
        case Types::LedMode::kFlash:
          updateFlash(id, nowMs);
          break;
        case Types::LedMode::kHeartbeat:
          updateHeartbeat(id, nowMs);
          break;
        case Types::LedMode::kOff:
        case Types::LedMode::kOn:
        case Types::LedMode::kRunning:
        default:
          break;
      }
    }
  }

  shift_.update();
}

bool LedManager::isOn(Types::LedId id) const {
  return isValid(id) && state(id).outputOn;
}

Types::LedMode LedManager::mode(Types::LedId id) const {
  return isValid(id) ? state(id).mode : Types::LedMode::kOff;
}

uint16_t LedManager::outputMask() const {
  return shift_.value();
}

void LedManager::setLedOutput(Types::LedId id, bool on) {
  if (!isValid(id)) {
    return;
  }

  state(id).outputOn = on;
  applyLedOutput(id);
}

void LedManager::applyLedOutput(Types::LedId id) {
  if (!isValid(id)) {
    return;
  }

  const uint8_t index = Types::toIndex(id);
  leds_[index].outputOn ? shift_.setBit(index) : shift_.clearBit(index);
}

void LedManager::updateBlink(Types::LedId id, uint32_t nowMs) {
  LedState& led = state(id);

  if (static_cast<uint32_t>(nowMs - led.lastToggleMs) < led.intervalMs) {
    return;
  }

  led.lastToggleMs = nowMs;
  setLedOutput(id, !led.outputOn);
}

void LedManager::updateFlash(Types::LedId id, uint32_t nowMs) {
  LedState& led = state(id);

  if (static_cast<uint32_t>(nowMs - led.startedAtMs) < led.durationMs) {
    return;
  }

  led.mode = led.baseOn ? Types::LedMode::kOn : Types::LedMode::kOff;
  setLedOutput(id, led.baseOn);
}

void LedManager::updateHeartbeat(Types::LedId id, uint32_t nowMs) {
  LedState& led = state(id);
  const uint32_t phase =
      static_cast<uint32_t>(nowMs - led.startedAtMs) %
      Config::Leds::kHeartbeatPeriodMs;

  const bool firstPulse = phase < Config::Leds::kHeartbeatOnMs;
  const bool secondPulse =
      phase >= (Config::Leds::kHeartbeatOnMs + Config::Leds::kHeartbeatGapMs) &&
      phase < (Config::Leds::kHeartbeatOnMs + Config::Leds::kHeartbeatGapMs +
               Config::Leds::kHeartbeatOnMs);

  setLedOutput(id, firstPulse || secondPulse);
}

void LedManager::updateRunning(uint32_t nowMs) {
  if (static_cast<uint32_t>(nowMs - runningLastStepMs) < runningStepMs_) {
    return;
  }

  runningLastStepMs_ = nowMs;
  runningIndex_ = static_cast<uint8_t>((runningIndex_ + 1) %
                                       Config::Leds::kLedCount);

  for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
    const Types::LedId id = static_cast<Types::LedId>(index);
    leds_[index].outputOn = index == runningIndex_;
    applyLedOutput(id);
  }
}

void LedManager::stopRunning() {
  if (!runningActive_) {
    return;
  }

  runningActive_ = false;

  for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
    LedState& led = leds_[index];

    if (led.mode == Types::LedMode::kRunning) {
      led.mode = led.baseOn ? Types::LedMode::kOn : Types::LedMode::kOff;
      led.outputOn = led.baseOn;
      applyLedOutput(static_cast<Types::LedId>(index));
    }
  }
}

bool LedManager::isValid(Types::LedId id) const {
  return Types::isValid(id);
}

LedManager::LedState& LedManager::state(Types::LedId id) {
  return leds_[Types::toIndex(id)];
}

const LedManager::LedState& LedManager::state(Types::LedId id) const {
  return leds_[Types::toIndex(id)];
}
