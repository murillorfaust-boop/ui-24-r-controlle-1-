#include "System.h"

SystemController System;

SystemController::SystemController() : effects_(leds_) {}

void SystemController::begin() {
  Serial.begin(Config::Hardware::kSerialMonitorBaud);

  state_ = Types::SystemState::kBooting;
  lastError_ = Types::ErrorCode::kNone;

  leds_.begin();
  inputs_.begin();
  uart_.begin();
  healthCheck_.begin();
  effects_.begin();
  effects_.powerOn();

  const uint32_t nowMs = millis();
  lastUpdateMs_ = nowMs;
  lastHeartbeatMs_ = nowMs;
  initialized_ = true;
  state_ = Types::SystemState::kRunning;

  if (Config::Debug::kEnabled) {
    Serial.println("System boot complete");
  }
}

void SystemController::update() {
  if (!initialized_) {
    begin();
  }

  const uint32_t nowMs = millis();
  healthCheck_.update(nowMs);
  updateWatchdog(nowMs);

  updateInputs();
  updateUart();
  effects_.update();
  uart_.update();

  if (state_ == Types::SystemState::kFault && lastError_ == Types::ErrorCode::kNone) {
    clearFault();
  }

  lastUpdateMs_ = nowMs;
  healthCheck_.markLoop();
}

Types::SystemState SystemController::state() const {
  return state_;
}

Types::ErrorCode SystemController::lastError() const {
  return lastError_;
}

void SystemController::updateInputs() {
  inputs_.update();

  Types::ButtonEvent event;
  while (inputs_.readEvent(event)) {
    ++stats_.buttonEventsProcessed;
    handleButtonEvent(event);
  }
}

void SystemController::updateUart() {
  uart_.update();

  if (uart_.lastError() != Types::ErrorCode::kNone) {
    lastError_ = uart_.lastError();
    healthCheck_.reportError(lastError_);
  }

  Types::UartFrame frame;
  while (uart_.readFrame(frame)) {
    ++stats_.framesProcessed;
    handleFrame(frame);
  }
}

void SystemController::handleButtonEvent(const Types::ButtonEvent& event) {
  if (!uart_.sendButtonEvent(event)) {
    setFault(Types::ErrorCode::kTxQueueOverflow);
  }
}

void SystemController::handleFrame(const Types::UartFrame& frame) {
  switch (frame.command) {
    case Types::UartCommand::kSetLed:
    case Types::UartCommand::kClearLed:
    case Types::UartCommand::kToggleLed:
    case Types::UartCommand::kSetLedMask:
      handleLedCommand(frame);
      break;

    case Types::UartCommand::kRunEffect:
    case Types::UartCommand::kStopEffect:
      handleEffectCommand(frame);
      break;

    case Types::UartCommand::kPing:
      uart_.sendFrame(Types::UartCommand::kPong, frame.id, frame.value);
      break;

    case Types::UartCommand::kGetStatus:
      if (Config::Debug::kEnabled) {
        Serial.println("Diagnostic command: GET_STATUS");
      }
      uart_.sendFrame(Types::UartCommand::kStatus,
                      static_cast<uint8_t>(Types::UartCommand::kGetStatus),
                      static_cast<uint8_t>(state_));
      break;

    case Types::UartCommand::kGetVersion:
      if (Config::Debug::kEnabled) {
        Serial.println("Diagnostic command: GET_VERSION");
      }
      uart_.sendFrame(Types::UartCommand::kStatus,
                      static_cast<uint8_t>(Types::UartCommand::kGetVersion),
                      0x10);
      break;

    case Types::UartCommand::kGetUptime:
      if (Config::Debug::kEnabled) {
        Serial.println("Diagnostic command: GET_UPTIME");
      }
      uart_.sendFrame(Types::UartCommand::kStatus,
                      static_cast<uint8_t>(Types::UartCommand::kGetUptime),
                      static_cast<uint8_t>((healthCheck_.uptimeMs() / 1000UL) &
                                           0xFFU));
      break;

    case Types::UartCommand::kGetHealth:
      if (Config::Debug::kEnabled) {
        Serial.println("Diagnostic command: GET_HEALTH");
      }
      uart_.sendFrame(Types::UartCommand::kStatus,
                      static_cast<uint8_t>(Types::UartCommand::kGetHealth),
                      healthCheck_.healthy() ? 1 : 0);
      break;

    case Types::UartCommand::kGetErrors:
      if (Config::Debug::kEnabled) {
        Serial.println("Diagnostic command: GET_ERRORS");
      }
      uart_.sendFrame(Types::UartCommand::kStatus,
                      static_cast<uint8_t>(Types::UartCommand::kGetErrors),
                      static_cast<uint8_t>(lastError_));
      break;

    case Types::UartCommand::kGetStats:
      if (Config::Debug::kEnabled) {
        Serial.println("Diagnostic command: GET_STATS");
      }
      uart_.sendFrame(Types::UartCommand::kStatus,
                      static_cast<uint8_t>(Types::UartCommand::kGetStats),
                      static_cast<uint8_t>(
                          (stats_.buttonEventsProcessed +
                           stats_.framesProcessed + stats_.faultsRegistered +
                           uart_.stats().framesSent +
                           uart_.stats().framesReceived) &
                          0xFFU));
      break;

    case Types::UartCommand::kStatus:
      effects_.status(frame.value);
      break;

    case Types::UartCommand::kError:
      setFault(static_cast<Types::ErrorCode>(frame.value));
      break;

    case Types::UartCommand::kAck:
    case Types::UartCommand::kNak:
    case Types::UartCommand::kPong:
      break;

    default:
      uart_.sendNak(Types::ErrorCode::kInvalidCommand, frame.id);
      setFault(Types::ErrorCode::kInvalidCommand);
      break;
  }
}

void SystemController::handleLedCommand(const Types::UartFrame& frame) {
  if (frame.command == Types::UartCommand::kSetLedMask) {
    const uint16_t mask =
        static_cast<uint16_t>(frame.id) | (static_cast<uint16_t>(frame.value) << 8);

    for (uint8_t index = 0; index < Config::Leds::kLedCount; ++index) {
      const Types::LedId id = static_cast<Types::LedId>(index);
      (mask & (1U << index)) != 0 ? leds_.on(id) : leds_.off(id);
    }
    return;
  }

  const Types::LedId ledId = static_cast<Types::LedId>(frame.id);
  if (!Types::isValid(ledId)) {
    uart_.sendNak(Types::ErrorCode::kInvalidLed, frame.id);
    setFault(Types::ErrorCode::kInvalidLed);
    return;
  }

  switch (frame.command) {
    case Types::UartCommand::kSetLed:
      frame.value == 0 ? leds_.off(ledId) : leds_.on(ledId);
      break;
    case Types::UartCommand::kClearLed:
      leds_.off(ledId);
      break;
    case Types::UartCommand::kToggleLed:
      leds_.toggle(ledId);
      break;
    default:
      break;
  }
}

void SystemController::handleEffectCommand(const Types::UartFrame& frame) {
  if (frame.command == Types::UartCommand::kStopEffect) {
    effects_.stop();
    return;
  }

  const Types::EffectId effect = static_cast<Types::EffectId>(frame.id);
  const Types::LedId ledId = static_cast<Types::LedId>(frame.value);

  switch (effect) {
    case Types::EffectId::kPowerOn:
      effects_.powerOn();
      break;
    case Types::EffectId::kRunning:
      effects_.running();
      break;
    case Types::EffectId::kBlink:
      Types::isValid(ledId) ? effects_.blink(ledId)
                            : setFault(Types::ErrorCode::kInvalidLed);
      break;
    case Types::EffectId::kHeartbeat:
      Types::isValid(ledId) ? effects_.heartbeat(ledId)
                            : setFault(Types::ErrorCode::kInvalidLed);
      break;
    case Types::EffectId::kError:
      effects_.error(lastError_);
      break;
    case Types::EffectId::kStatus:
      effects_.status(frame.value);
      break;
    case Types::EffectId::kNone:
    default:
      uart_.sendNak(Types::ErrorCode::kInvalidCommand, frame.id);
      setFault(Types::ErrorCode::kInvalidCommand);
      break;
  }
}

void SystemController::updateWatchdog(uint32_t nowMs) {
  if (lastUpdateMs_ != 0 &&
      static_cast<uint32_t>(nowMs - lastUpdateMs_) >
          Config::System::kWatchdogTimeoutMs) {
    setFault(Types::ErrorCode::kWatchdogTimeout);
    healthCheck_.reportError(Types::ErrorCode::kWatchdogTimeout);
  }

  if (static_cast<uint32_t>(nowMs - lastHeartbeatMs_) >=
      Config::System::kHeartbeatIntervalMs) {
    lastHeartbeatMs_ = nowMs;
    healthCheck_.acknowledgeHeartbeat(nowMs);
    uart_.sendFrame(Types::UartCommand::kStatus, static_cast<uint8_t>(state_),
                    static_cast<uint8_t>(lastError_));
  }
}

void SystemController::setFault(Types::ErrorCode error) {
  if (error == Types::ErrorCode::kNone) {
    return;
  }

  lastError_ = error;
  healthCheck_.reportError(error);
  ++stats_.faultsRegistered;
  state_ = Types::SystemState::kFault;
  effects_.error(error);

  if (Config::Debug::kEnabled) {
    Serial.print("System fault: ");
    Serial.println(static_cast<uint8_t>(error));
  }
}

void SystemController::clearFault() {
  lastError_ = Types::ErrorCode::kNone;
  healthCheck_.clearError();
  state_ = Types::SystemState::kRunning;
}
