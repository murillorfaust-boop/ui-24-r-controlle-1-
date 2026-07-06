#pragma once

#include <Arduino.h>

#include "LedManager.h"
#include "Types.h"
#include "config.h"

class Effects {
 public:
  explicit Effects(LedManager& leds);

  void begin();
  void update();

  void powerOn();
  void running();
  void blink(Types::LedId id,
             uint32_t intervalMs = Config::Leds::kDefaultBlinkIntervalMs);
  void heartbeat(Types::LedId id);
  void error(Types::ErrorCode code = Types::ErrorCode::kNone);
  void status(uint8_t statusCode);
  void stop();

  Types::EffectId current() const;
  Types::EffectState state() const;
  bool active() const;
  Types::ErrorCode lastError() const;
  uint8_t lastStatus() const;

 private:
  LedManager& leds_;
  Types::EffectId currentEffect_ = Types::EffectId::kNone;
  Types::EffectState state_ = Types::EffectState::kIdle;
  Types::ErrorCode lastError_ = Types::ErrorCode::kNone;
  uint8_t lastStatus_ = 0;
  uint8_t step_ = 0;
  uint8_t repeatCount_ = 0;
  uint32_t startedAtMs_ = 0;
  uint32_t lastStepMs_ = 0;
  bool initialized_ = false;

  void start(Types::EffectId effect);
  void updatePowerOn(uint32_t nowMs);
  void updateRunning(uint32_t nowMs);
  void updateError(uint32_t nowMs);
  void updateStatus(uint32_t nowMs);
  void finish();
  void setSingleLed(uint8_t index);
};
