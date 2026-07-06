#pragma once

#include <Arduino.h>

#include "Shift595.h"
#include "Types.h"
#include "config.h"

class LedManager {
 public:
  LedManager() = default;

  void begin();

  void on(Types::LedId id);
  void off(Types::LedId id);
  void toggle(Types::LedId id);
  void blink(Types::LedId id,
             uint32_t intervalMs = Config::Leds::kDefaultBlinkIntervalMs);
  void flash(Types::LedId id,
             uint32_t durationMs = Config::Leds::kDefaultFlashDurationMs);
  void heartbeat(Types::LedId id);
  void running(uint32_t stepMs = Config::Leds::kRunningStepMs);

  void allOn();
  void allOff();
  void update();

  bool isOn(Types::LedId id) const;
  Types::LedMode mode(Types::LedId id) const;
  uint16_t outputMask() const;

 private:
  struct LedState {
    Types::LedMode mode = Types::LedMode::kOff;
    bool outputOn = false;
    bool baseOn = false;
    uint32_t intervalMs = Config::Leds::kDefaultBlinkIntervalMs;
    uint32_t durationMs = 0;
    uint32_t startedAtMs = 0;
    uint32_t lastToggleMs = 0;
  };

  Shift595 shift_;
  LedState leds_[Config::Leds::kLedCount];
  bool initialized_ = false;
  bool runningActive_ = false;
  uint8_t runningIndex_ = 0;
  uint32_t runningStepMs_ = Config::Leds::kRunningStepMs;
  uint32_t runningLastStepMs_ = 0;

  void setLedOutput(Types::LedId id, bool on);
  void applyLedOutput(Types::LedId id);
  void updateBlink(Types::LedId id, uint32_t nowMs);
  void updateFlash(Types::LedId id, uint32_t nowMs);
  void updateHeartbeat(Types::LedId id, uint32_t nowMs);
  void updateRunning(uint32_t nowMs);
  void stopRunning();

  bool isValid(Types::LedId id) const;
  LedState& state(Types::LedId id);
  const LedState& state(Types::LedId id) const;
};
