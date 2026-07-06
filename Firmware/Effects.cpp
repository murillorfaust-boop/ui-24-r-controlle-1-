#include "Effects.h"

Effects::Effects(LedManager& leds) : leds_(leds) {}

void Effects::begin() {
  currentEffect_ = Types::EffectId::kNone;
  state_ = Types::EffectState::kIdle;
  lastError_ = Types::ErrorCode::kNone;
  lastStatus_ = 0;
  step_ = 0;
  repeatCount_ = 0;
  startedAtMs_ = millis();
  lastStepMs_ = startedAtMs_;
  initialized_ = true;
}

void Effects::update() {
  if (!initialized_) {
    begin();
  }

  const uint32_t nowMs = millis();

  switch (currentEffect_) {
    case Types::EffectId::kPowerOn:
      updatePowerOn(nowMs);
      break;
    case Types::EffectId::kRunning:
      updateRunning(nowMs);
      break;
    case Types::EffectId::kError:
      updateError(nowMs);
      break;
    case Types::EffectId::kStatus:
      updateStatus(nowMs);
      break;
    case Types::EffectId::kBlink:
    case Types::EffectId::kHeartbeat:
    case Types::EffectId::kNone:
    default:
      break;
  }

  leds_.update();
}

void Effects::powerOn() {
  start(Types::EffectId::kPowerOn);
  leds_.allOff();
  setSingleLed(0);
}

void Effects::running() {
  start(Types::EffectId::kRunning);
  leds_.running(Config::Leds::kRunningStepMs);
}

void Effects::blink(Types::LedId id, uint32_t intervalMs) {
  if (!Types::isValid(id)) {
    return;
  }

  start(Types::EffectId::kBlink);
  leds_.blink(id, intervalMs);
}

void Effects::heartbeat(Types::LedId id) {
  if (!Types::isValid(id)) {
    return;
  }

  start(Types::EffectId::kHeartbeat);
  leds_.heartbeat(id);
}

void Effects::error(Types::ErrorCode code) {
  lastError_ = code;
  start(Types::EffectId::kError);
  leds_.allOff();
}

void Effects::status(uint8_t statusCode) {
  lastStatus_ = statusCode;
  start(Types::EffectId::kStatus);
  leds_.allOff();
}

void Effects::stop() {
  finish();
  leds_.allOff();
}

Types::EffectId Effects::current() const {
  return currentEffect_;
}

Types::EffectState Effects::state() const {
  return state_;
}

bool Effects::active() const {
  return currentEffect_ != Types::EffectId::kNone &&
         state_ != Types::EffectState::kIdle &&
         state_ != Types::EffectState::kComplete;
}

Types::ErrorCode Effects::lastError() const {
  return lastError_;
}

uint8_t Effects::lastStatus() const {
  return lastStatus_;
}

void Effects::start(Types::EffectId effect) {
  const uint32_t nowMs = millis();
  currentEffect_ = effect;
  state_ = Types::EffectState::kStarting;
  step_ = 0;
  repeatCount_ = 0;
  startedAtMs_ = nowMs;
  lastStepMs_ = nowMs;
}

void Effects::updatePowerOn(uint32_t nowMs) {
  state_ = Types::EffectState::kActive;

  if (step_ < Config::Leds::kLedCount &&
      static_cast<uint32_t>(nowMs - lastStepMs_) >=
          Config::Effects::kPowerOnStepMs) {
    setSingleLed(step_);
    ++step_;
    lastStepMs_ = nowMs;
    return;
  }

  if (step_ >= Config::Leds::kLedCount &&
      static_cast<uint32_t>(nowMs - lastStepMs_) >=
          Config::Effects::kPowerOnHoldMs) {
    leds_.allOff();
    finish();
  }
}

void Effects::updateRunning(uint32_t nowMs) {
  (void)nowMs;
  state_ = Types::EffectState::kActive;
}

void Effects::updateError(uint32_t nowMs) {
  state_ = Types::EffectState::kActive;

  if (static_cast<uint32_t>(nowMs - lastStepMs_) <
      Config::Effects::kErrorBlinkMs) {
    return;
  }

  lastStepMs_ = nowMs;

  if ((step_ % 2) == 0) {
    leds_.allOn();
  } else {
    leds_.allOff();
    ++repeatCount_;
  }

  ++step_;

  if (repeatCount_ >= 3) {
    finish();
  }
}

void Effects::updateStatus(uint32_t nowMs) {
  state_ = Types::EffectState::kActive;

  if (static_cast<uint32_t>(nowMs - lastStepMs_) <
      Config::Effects::kStatusBlinkMs) {
    return;
  }

  lastStepMs_ = nowMs;
  const uint8_t bitIndex = static_cast<uint8_t>(step_ % Config::Leds::kLedCount);
  const bool statusBit = (lastStatus_ & (1U << (bitIndex % 8))) != 0;

  statusBit ? setSingleLed(bitIndex) : leds_.allOff();
  ++step_;

  if (step_ >= Config::Leds::kLedCount) {
    finish();
  }
}

void Effects::finish() {
  currentEffect_ = Types::EffectId::kNone;
  state_ = Types::EffectState::kComplete;
  step_ = 0;
  repeatCount_ = 0;
}

void Effects::setSingleLed(uint8_t index) {
  leds_.allOff();

  if (index < Config::Leds::kLedCount) {
    leds_.on(static_cast<Types::LedId>(index));
  }
}
