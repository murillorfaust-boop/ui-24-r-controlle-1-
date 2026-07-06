#include "Shift595.h"

void Shift595::begin() {
  pinMode(Config::Shift595::kDataPin, OUTPUT);
  pinMode(Config::Shift595::kClockPin, OUTPUT);
  pinMode(Config::Shift595::kLatchPin, OUTPUT);

  digitalWrite(Config::Shift595::kDataPin, LOW);
  digitalWrite(Config::Shift595::kClockPin, LOW);
  digitalWrite(Config::Shift595::kLatchPin, LOW);

  outputValue_ = 0;
  latchedValue_ = 0;
  dirty_ = true;
  initialized_ = true;
  update();
}

void Shift595::write(uint16_t value) {
  value &= Config::Shift595::kAllOutputsMask;

  if (outputValue_ == value && initialized_) {
    return;
  }

  outputValue_ = value;
  dirty_ = true;
}

void Shift595::setBit(uint8_t bit) {
  if (!isValidBit(bit)) {
    return;
  }

  write(static_cast<uint16_t>(outputValue_ | (1U << bit)));
}

void Shift595::clearBit(uint8_t bit) {
  if (!isValidBit(bit)) {
    return;
  }

  write(static_cast<uint16_t>(outputValue_ & ~(1U << bit)));
}

void Shift595::toggleBit(uint8_t bit) {
  if (!isValidBit(bit)) {
    return;
  }

  write(static_cast<uint16_t>(outputValue_ ^ (1U << bit)));
}

void Shift595::clear() {
  write(0);
}

void Shift595::setAll() {
  write(Config::Shift595::kAllOutputsMask);
}

void Shift595::update() {
  if (!initialized_) {
    begin();
    return;
  }

  if (!dirty_ && latchedValue_ == outputValue_) {
    return;
  }

  latchValue(outputValue_);
  latchedValue_ = outputValue_;
  dirty_ = false;
}

uint16_t Shift595::value() const {
  return outputValue_;
}

bool Shift595::bit(uint8_t bit) const {
  return isValidBit(bit) && ((outputValue_ & (1U << bit)) != 0);
}

bool Shift595::dirty() const {
  return dirty_;
}

bool Shift595::isValidBit(uint8_t bit) const {
  return bit < Config::Shift595::kOutputCount;
}

void Shift595::latchValue(uint16_t value) {
  digitalWrite(Config::Shift595::kLatchPin, LOW);

  for (int8_t bit = Config::Shift595::kOutputCount - 1; bit >= 0; --bit) {
    digitalWrite(Config::Shift595::kClockPin, LOW);
    digitalWrite(Config::Shift595::kDataPin,
                 (value & (1U << bit)) != 0 ? HIGH : LOW);
    digitalWrite(Config::Shift595::kClockPin, HIGH);
  }

  digitalWrite(Config::Shift595::kClockPin, LOW);
  digitalWrite(Config::Shift595::kLatchPin, HIGH);
  digitalWrite(Config::Shift595::kLatchPin, LOW);
}
