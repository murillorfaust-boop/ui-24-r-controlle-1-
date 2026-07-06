#pragma once

#include <Arduino.h>

#include "Effects.h"
#include "HealthCheck.h"
#include "InputManager.h"
#include "LedManager.h"
#include "Types.h"
#include "UartManager.h"
#include "config.h"

class SystemController {
 public:
  SystemController();

  void begin();
  void update();

  Types::SystemState state() const;
  Types::ErrorCode lastError() const;

 private:
  struct SystemStats {
    uint32_t buttonEventsProcessed = 0;
    uint32_t framesProcessed = 0;
    uint32_t faultsRegistered = 0;
  };

  InputManager inputs_;
  LedManager leds_;
  Effects effects_;
  UartManager uart_;
  HealthCheck healthCheck_;

  Types::SystemState state_ = Types::SystemState::kBooting;
  Types::ErrorCode lastError_ = Types::ErrorCode::kNone;
  uint32_t lastUpdateMs_ = 0;
  uint32_t lastHeartbeatMs_ = 0;
  SystemStats stats_;
  uint32_t& buttonEventsProcessed_ = stats_.buttonEventsProcessed;
  uint32_t& framesProcessed_ = stats_.framesProcessed;
  uint32_t& faultsRegistered_ = stats_.faultsRegistered;
  bool initialized_ = false;

  void updateInputs();
  void updateUart();
  void handleButtonEvent(const Types::ButtonEvent& event);
  void handleFrame(const Types::UartFrame& frame);
  void handleLedCommand(const Types::UartFrame& frame);
  void handleEffectCommand(const Types::UartFrame& frame);
  void updateWatchdog(uint32_t nowMs);
  void setFault(Types::ErrorCode error);
  void clearFault();
};

extern SystemController System;
