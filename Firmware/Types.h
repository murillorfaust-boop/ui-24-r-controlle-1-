#pragma once

#include <Arduino.h>

#include "config.h"

namespace Types {

enum class ButtonGroup : uint8_t {
  kMute = 0,
  kBank = 1,
  kUnknown = 0xFF
};

enum class ButtonId : uint8_t {
  kMute1 = 0,
  kMute2,
  kMute3,
  kMute4,
  kMute5,
  kMute6,
  kMute7,
  kMute8,
  kBank1,
  kBank2,
  kBank3,
  kBank4,
  kBank5,
  kCount,
  kInvalid = 0xFF
};

enum class LedId : uint8_t {
  kLed1 = 0,
  kLed2,
  kLed3,
  kLed4,
  kLed5,
  kLed6,
  kLed7,
  kLed8,
  kLed9,
  kLed10,
  kLed11,
  kLed12,
  kLed13,
  kLed14,
  kLed15,
  kLed16,
  kCount,
  kInvalid = 0xFF
};

enum class ButtonEventType : uint8_t {
  kNone = 0,
  kPressed,
  kReleased,
  kHeld,
  kLongPress,
  kDoubleClick
};

enum class LedMode : uint8_t {
  kOff = 0,
  kOn,
  kBlink,
  kFlash,
  kHeartbeat,
  kRunning
};

enum class EffectId : uint8_t {
  kNone = 0,
  kPowerOn,
  kRunning,
  kBlink,
  kHeartbeat,
  kError,
  kStatus
};

enum class EffectState : uint8_t {
  kIdle = 0,
  kStarting,
  kActive,
  kFinishing,
  kComplete
};

enum class UartCommand : uint8_t {
  kNone = 0x00,
  kAck = Config::Uart::kAckCommand,
  kNak = Config::Uart::kNakCommand,
  kButtonEvent = 0x20,
  kSetLed = 0x30,
  kClearLed = 0x31,
  kToggleLed = 0x32,
  kSetLedMask = 0x33,
  kRunEffect = 0x40,
  kStopEffect = 0x41,
  kGetStatus = 0x60,
  kGetVersion = 0x61,
  kGetUptime = 0x62,
  kGetHealth = 0x63,
  kGetErrors = 0x64,
  kGetStats = 0x65,
  kPing = 0x70,
  kPong = 0x71,
  kStatus = 0x72,
  kError = 0x7F
};

enum class UartParseState : uint8_t {
  kWaitingHeader = 0,
  kReadingCommand,
  kReadingId,
  kReadingValue,
  kReadingCrc
};

enum class SystemState : uint8_t {
  kBooting = 0,
  kRunning,
  kFault,
  kSafeMode
};

enum class ErrorCode : uint8_t {
  kNone = 0,
  kInvalidButton,
  kInvalidLed,
  kInvalidCommand,
  kCrcMismatch,
  kRxQueueOverflow,
  kTxQueueOverflow,
  kUartTimeout,
  kWatchdogTimeout
};

struct ButtonEvent {
  ButtonId id = ButtonId::kInvalid;
  ButtonGroup group = ButtonGroup::kUnknown;
  ButtonEventType type = ButtonEventType::kNone;
  uint32_t timestampMs = 0;
};

struct UartFrame {
  uint8_t header = Config::Uart::kFrameHeader;
  UartCommand command = UartCommand::kNone;
  uint8_t id = 0;
  uint8_t value = 0;
  uint8_t crc = 0;
};

struct LedCommand {
  LedId id = LedId::kInvalid;
  LedMode mode = LedMode::kOff;
  uint32_t intervalMs = Config::Leds::kDefaultBlinkIntervalMs;
  uint32_t durationMs = 0;
};

constexpr uint8_t toIndex(ButtonId id) {
  return static_cast<uint8_t>(id);
}

constexpr uint8_t toIndex(LedId id) {
  return static_cast<uint8_t>(id);
}

constexpr bool isValid(ButtonId id) {
  return toIndex(id) < Config::Inputs::kButtonCount;
}

constexpr bool isValid(LedId id) {
  return toIndex(id) < Config::Leds::kLedCount;
}

constexpr ButtonGroup buttonGroup(ButtonId id) {
  return !isValid(id) ? ButtonGroup::kUnknown
                      : (toIndex(id) < Config::Inputs::kMuteButtonCount
                             ? ButtonGroup::kMute
                             : ButtonGroup::kBank);
}

constexpr uint16_t ledMask(LedId id) {
  return isValid(id) ? static_cast<uint16_t>(1U << toIndex(id)) : 0U;
}

static_assert(static_cast<uint8_t>(ButtonId::kCount) ==
                  Config::Inputs::kButtonCount,
              "ButtonId count must match Config::Inputs::kButtonCount");

static_assert(static_cast<uint8_t>(LedId::kCount) == Config::Leds::kLedCount,
              "LedId count must match Config::Leds::kLedCount");

static_assert(Config::Uart::kFrameSize == sizeof(UartFrame),
              "UartFrame must match the configured binary frame size");

}  // namespace Types
