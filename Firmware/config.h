#pragma once

#include <Arduino.h>

namespace Config {

namespace Hardware {
constexpr const char* kFirmwareName = "UI24R-MIDI-ESP32-IO";
constexpr const char* kFirmwareRole = "ESP32-1-IO";
constexpr uint32_t kSerialMonitorBaud = 115200UL;
}  // namespace Hardware

namespace Debug {
constexpr bool kEnabled = false;
}  // namespace Debug

namespace Shift595 {
constexpr uint8_t kDataPin = 27;
constexpr uint8_t kClockPin = 23;
constexpr uint8_t kLatchPin = 22;

constexpr uint8_t kRegisterCount = 2;
constexpr uint8_t kBitsPerRegister = 8;
constexpr uint8_t kOutputCount = kRegisterCount * kBitsPerRegister;
constexpr uint16_t kAllOutputsMask = 0xFFFFU;
}  // namespace Shift595

namespace Inputs {
constexpr uint8_t kMuteButtonCount = 8;
constexpr uint8_t kBankButtonCount = 5;
constexpr uint8_t kButtonCount = kMuteButtonCount + kBankButtonCount;

constexpr uint8_t kMuteButtonPins[kMuteButtonCount] = {
    34, 35, 36, 39, 32, 33, 25, 26};

constexpr uint8_t kBankButtonPins[kBankButtonCount] = {
    4, 5, 12, 13, 14};

constexpr uint8_t kAllButtonPins[kButtonCount] = {
    34, 35, 36, 39, 32, 33, 25, 26, 4, 5, 12, 13, 14};

constexpr uint8_t kPressedLevel = LOW;
constexpr uint8_t kReleasedLevel = HIGH;
constexpr uint32_t kDebounceMs = 25UL;
constexpr uint32_t kLongPressMs = 750UL;
constexpr uint32_t kDoubleClickWindowMs = 350UL;
}  // namespace Inputs

namespace Leds {
constexpr uint8_t kLedCount = Shift595::kOutputCount;
constexpr uint32_t kDefaultBlinkIntervalMs = 500UL;
constexpr uint32_t kDefaultFlashDurationMs = 120UL;
constexpr uint32_t kHeartbeatOnMs = 80UL;
constexpr uint32_t kHeartbeatGapMs = 120UL;
constexpr uint32_t kHeartbeatPeriodMs = 1200UL;
constexpr uint32_t kRunningStepMs = 80UL;
}  // namespace Leds

namespace Effects {
constexpr uint32_t kPowerOnStepMs = 45UL;
constexpr uint32_t kPowerOnHoldMs = 180UL;
constexpr uint32_t kErrorBlinkMs = 120UL;
constexpr uint32_t kStatusBlinkMs = 250UL;
}  // namespace Effects

namespace Uart {
constexpr uint8_t kPortNumber = 2;
constexpr uint8_t kTxPin = 17;
constexpr uint8_t kRxPin = 16;
constexpr uint32_t kBaudRate = 115200UL;

constexpr uint8_t kFrameHeader = 0xA5;
constexpr uint8_t kAckCommand = 0x06;
constexpr uint8_t kNakCommand = 0x15;
constexpr uint8_t kFrameSize = 5;
constexpr uint8_t kTxQueueSize = 32;
constexpr uint8_t kRxQueueSize = 32;
constexpr uint32_t kFrameTimeoutMs = 20UL;
}  // namespace Uart

namespace System {
constexpr uint32_t kWatchdogTimeoutMs = 3000UL;
constexpr uint32_t kHeartbeatIntervalMs = 1000UL;
}  // namespace System

}  // namespace Config
