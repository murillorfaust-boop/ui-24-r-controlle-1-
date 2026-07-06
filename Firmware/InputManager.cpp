#include "InputManager.h"

void InputManager::begin() {
  const uint32_t nowMs = millis();

  for (uint8_t index = 0; index < Config::Inputs::kButtonCount; ++index) {
    pinMode(pinForIndex(index), INPUT_PULLUP);

    const bool rawPressed =
        digitalRead(pinForIndex(index)) == Config::Inputs::kPressedLevel;

    ButtonState& button = buttons_[index];
    button.rawPressed = rawPressed;
    button.stablePressed = rawPressed;
    button.previousStablePressed = rawPressed;
    button.pressedEvent = false;
    button.releasedEvent = false;
    button.longPressEvent = false;
    button.doubleClickEvent = false;
    button.longPressSent = false;
    button.waitingSecondClick = false;
    button.lastRawChangeMs = nowMs;
    button.pressedAtMs = rawPressed ? nowMs : 0;
    button.releasedAtMs = rawPressed ? 0 : nowMs;
    button.lastClickMs = 0;
  }

  clearEvents();
  initialized_ = true;
}

void InputManager::update() {
  if (!initialized_) {
    begin();
  }

  const uint32_t nowMs = millis();
  clearTransientEvents();

  for (uint8_t index = 0; index < Config::Inputs::kButtonCount; ++index) {
    updateButton(index, nowMs);
  }
}

bool InputManager::pressed(Types::ButtonId id) const {
  return eventFor(id, Types::ButtonEventType::kPressed);
}

bool InputManager::released(Types::ButtonId id) const {
  return eventFor(id, Types::ButtonEventType::kReleased);
}

bool InputManager::held(Types::ButtonId id) const {
  return Types::isValid(id) && buttons_[Types::toIndex(id)].stablePressed;
}

bool InputManager::longPress(Types::ButtonId id) const {
  return eventFor(id, Types::ButtonEventType::kLongPress);
}

bool InputManager::doubleClick(Types::ButtonId id) const {
  return eventFor(id, Types::ButtonEventType::kDoubleClick);
}

bool InputManager::hasEvent() const {
  return eventCount_ > 0;
}

bool InputManager::readEvent(Types::ButtonEvent& event) {
  if (!hasEvent()) {
    return false;
  }

  event = eventQueue_[eventTail_];
  eventTail_ = static_cast<uint8_t>((eventTail_ + 1) % kEventQueueSize);
  --eventCount_;
  return true;
}

void InputManager::clearEvents() {
  eventHead_ = 0;
  eventTail_ = 0;
  eventCount_ = 0;
}

void InputManager::updateButton(uint8_t index, uint32_t nowMs) {
  if (!isValidIndex(index)) {
    return;
  }

  ButtonState& button = buttons_[index];
  const bool sampledPressed =
      digitalRead(pinForIndex(index)) == Config::Inputs::kPressedLevel;

  if (sampledPressed != button.rawPressed) {
    button.rawPressed = sampledPressed;
    button.lastRawChangeMs = nowMs;
  }

  const bool debounceElapsed =
      static_cast<uint32_t>(nowMs - button.lastRawChangeMs) >=
      Config::Inputs::kDebounceMs;

  if (debounceElapsed && button.stablePressed != button.rawPressed) {
    button.previousStablePressed = button.stablePressed;
    button.stablePressed = button.rawPressed;

    const Types::ButtonId id = idForIndex(index);

    if (button.stablePressed) {
      button.pressedEvent = true;
      button.pressedAtMs = nowMs;
      button.longPressSent = false;
      enqueueEvent(id, Types::ButtonEventType::kPressed, nowMs);
    } else {
      button.releasedEvent = true;
      button.releasedAtMs = nowMs;
      enqueueEvent(id, Types::ButtonEventType::kReleased, nowMs);

      if (button.waitingSecondClick &&
          static_cast<uint32_t>(nowMs - button.lastClickMs) <=
              Config::Inputs::kDoubleClickWindowMs) {
        button.doubleClickEvent = true;
        button.waitingSecondClick = false;
        button.lastClickMs = 0;
        enqueueEvent(id, Types::ButtonEventType::kDoubleClick, nowMs);
      } else {
        button.waitingSecondClick = true;
        button.lastClickMs = nowMs;
      }
    }
  }

  if (button.stablePressed && !button.longPressSent &&
      static_cast<uint32_t>(nowMs - button.pressedAtMs) >=
          Config::Inputs::kLongPressMs) {
    button.longPressEvent = true;
    button.longPressSent = true;
    enqueueEvent(idForIndex(index), Types::ButtonEventType::kLongPress, nowMs);
  }

  if (button.waitingSecondClick &&
      static_cast<uint32_t>(nowMs - button.lastClickMs) >
          Config::Inputs::kDoubleClickWindowMs) {
    button.waitingSecondClick = false;
    button.lastClickMs = 0;
  }
}

void InputManager::clearTransientEvents() {
  for (uint8_t index = 0; index < Config::Inputs::kButtonCount; ++index) {
    buttons_[index].pressedEvent = false;
    buttons_[index].releasedEvent = false;
    buttons_[index].longPressEvent = false;
    buttons_[index].doubleClickEvent = false;
  }
}

void InputManager::enqueueEvent(Types::ButtonId id,
                                Types::ButtonEventType type,
                                uint32_t timestampMs) {
  if (!Types::isValid(id) || type == Types::ButtonEventType::kNone) {
    return;
  }

  const Types::ButtonEvent event = {
      id,
      Types::buttonGroup(id),
      type,
      timestampMs,
  };

  if (eventCount_ == kEventQueueSize) {
    eventQueue_[eventHead_] = event;
    eventHead_ = static_cast<uint8_t>((eventHead_ + 1) % kEventQueueSize);
    eventTail_ = static_cast<uint8_t>((eventTail_ + 1) % kEventQueueSize);
    return;
  }

  eventQueue_[eventHead_] = event;
  eventHead_ = static_cast<uint8_t>((eventHead_ + 1) % kEventQueueSize);
  ++eventCount_;
}

bool InputManager::eventFor(Types::ButtonId id,
                            Types::ButtonEventType type) const {
  if (!Types::isValid(id)) {
    return false;
  }

  const ButtonState& button = buttons_[Types::toIndex(id)];

  switch (type) {
    case Types::ButtonEventType::kPressed:
      return button.pressedEvent;
    case Types::ButtonEventType::kReleased:
      return button.releasedEvent;
    case Types::ButtonEventType::kLongPress:
      return button.longPressEvent;
    case Types::ButtonEventType::kDoubleClick:
      return button.doubleClickEvent;
    case Types::ButtonEventType::kHeld:
      return button.stablePressed;
    case Types::ButtonEventType::kNone:
    default:
      return false;
  }
}

bool InputManager::isValidIndex(uint8_t index) const {
  return index < Config::Inputs::kButtonCount;
}

uint8_t InputManager::pinForIndex(uint8_t index) const {
  return isValidIndex(index) ? Config::Inputs::kAllButtonPins[index] : 0;
}

Types::ButtonId InputManager::idForIndex(uint8_t index) const {
  return isValidIndex(index) ? static_cast<Types::ButtonId>(index)
                             : Types::ButtonId::kInvalid;
}
