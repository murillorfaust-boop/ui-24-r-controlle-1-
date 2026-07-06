#pragma once

#include <Arduino.h>

#include "Types.h"
#include "config.h"

class HealthCheck {
 public:
  HealthCheck() = default;

  void begin();
  void update(uint32_t nowMs);

  void markLoop();
  void reportError(Types::ErrorCode error);
  void clearError();

  bool healthy() const;
  bool heartbeatDue(uint32_t nowMs) const;
  bool watchdogWarning(uint32_t nowMs) const;

  Types::ErrorCode lastError() const;
  uint32_t uptimeMs() const;
  uint32_t lastLoopMs() const;
  uint32_t lastHeartbeatMs() const;

  void acknowledgeHeartbeat(uint32_t nowMs);

 private:
  Types::ErrorCode lastError_ = Types::ErrorCode::kNone;
  uint32_t bootMs_ = 0;
  uint32_t lastLoopMs_ = 0;
  uint32_t lastHeartbeatMs_ = 0;
  bool initialized_ = false;
};
