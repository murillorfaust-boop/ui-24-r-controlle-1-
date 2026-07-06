#pragma once

#include <Arduino.h>

#include "Types.h"
#include "config.h"

class InputManager {
 public:
  InputManager() = default;

  void begin();
  void update();

  bool pressed(Types::ButtonId id) const;
  bool released(Types::ButtonId id) const;
  bool held(Types::ButtonId id) const;
  bool longPress(Types::ButtonId id) const;
  bool doubleClick(Types::ButtonId id) const;

  bool hasEvent() const;
  bool readEvent(Types::ButtonEvent& event);

  void clearEvents();

 private:
  struct ButtonState {
    bool rawPressed = false;
    bool stablePressed = false;
    bool previousStablePressed = false;
    bool pressedEvent = false;
    bool releasedEvent = false;
    bool longPressEvent = false;
    bool doubleClickEvent = false;
    bool longPressSent = false;
    bool waitingSecondClick = false;
    uint32_t lastRawChangeMs = 0;
    uint32_t pressedAtMs = 0;
    uint32_t releasedAtMs = 0;
    uint32_t lastClickMs = 0;
  };

  static constexpr uint8_t kEventQueueSize = Config::Inputs::kButtonCount * 2;

  ButtonState buttons_[Config::Inputs::kButtonCount];
  Types::ButtonEvent eventQueue_[kEventQueueSize];
  uint8_t eventHead_ = 0;
  uint8_t eventTail_ = 0;
  uint8_t eventCount_ = 0;
  bool initialized_ = false;

  void updateButton(uint8_t index, uint32_t nowMs);
  void clearTransientEvents();
  void enqueueEvent(Types::ButtonId id, Types::ButtonEventType type,
                    uint32_t timestampMs);

  bool eventFor(Types::ButtonId id, Types::ButtonEventType type) const;
  bool isValidIndex(uint8_t index) const;
  uint8_t pinForIndex(uint8_t index) const;
  Types::ButtonId idForIndex(uint8_t index) const;
};
