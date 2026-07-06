#pragma once

#include <Arduino.h>

#include "config.h"

class Shift595 {
 public:
  Shift595() = default;

  void begin();

  void write(uint16_t value);
  void setBit(uint8_t bit);
  void clearBit(uint8_t bit);
  void toggleBit(uint8_t bit);
  void clear();
  void setAll();
  void update();

  uint16_t value() const;
  bool bit(uint8_t bit) const;
  bool dirty() const;

 private:
  uint16_t outputValue_ = 0;
  uint16_t latchedValue_ = 0;
  bool dirty_ = true;
  bool initialized_ = false;

  bool isValidBit(uint8_t bit) const;
  void latchValue(uint16_t value);
};
