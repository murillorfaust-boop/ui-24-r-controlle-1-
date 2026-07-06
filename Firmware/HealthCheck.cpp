#include "HealthCheck.h"

void HealthCheck::begin() {
  const uint32_t nowMs = millis();
  bootMs_ = nowMs;
  lastLoopMs_ = nowMs;
  lastHeartbeatMs_ = nowMs;
  lastError_ = Types::ErrorCode::kNone;
  initialized_ = true;
}

void HealthCheck::update(uint32_t nowMs) {
  if (!initialized_) {
    begin();
    return;
  }

  if (watchdogWarning(nowMs)) {
    reportError(Types::ErrorCode::kWatchdogTimeout);
  }
}

void HealthCheck::markLoop() {
  if (!initialized_) {
    begin();
  }

  lastLoopMs_ = millis();
}

void HealthCheck::reportError(Types::ErrorCode error) {
  if (error == Types::ErrorCode::kNone) {
    return;
  }

  lastError_ = error;
}

void HealthCheck::clearError() {
  lastError_ = Types::ErrorCode::kNone;
}

bool HealthCheck::healthy() const {
  return initialized_ && lastError_ == Types::ErrorCode::kNone;
}

bool HealthCheck::heartbeatDue(uint32_t nowMs) const {
  return initialized_ &&
         static_cast<uint32_t>(nowMs - lastHeartbeatMs_) >=
             Config::System::kHeartbeatIntervalMs;
}

bool HealthCheck::watchdogWarning(uint32_t nowMs) const {
  return initialized_ && lastLoopMs_ != 0 &&
         static_cast<uint32_t>(nowMs - lastLoopMs_) >
             Config::System::kWatchdogTimeoutMs;
}

Types::ErrorCode HealthCheck::lastError() const {
  return lastError_;
}

uint32_t HealthCheck::uptimeMs() const {
  return initialized_ ? static_cast<uint32_t>(millis() - bootMs_) : 0;
}

uint32_t HealthCheck::lastLoopMs() const {
  return lastLoopMs_;
}

uint32_t HealthCheck::lastHeartbeatMs() const {
  return lastHeartbeatMs_;
}

void HealthCheck::acknowledgeHeartbeat(uint32_t nowMs) {
  if (!initialized_) {
    begin();
  }

  lastHeartbeatMs_ = nowMs;
}
