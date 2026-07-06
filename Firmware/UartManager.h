#pragma once

#include <Arduino.h>

#include "Types.h"
#include "config.h"

class UartManager {
 public:
  struct UartStats {
    uint32_t framesSent = 0;
    uint32_t framesReceived = 0;
    uint32_t ackReceived = 0;
    uint32_t nakReceived = 0;
    uint32_t crcErrors = 0;
    uint32_t txOverflow = 0;
    uint32_t rxOverflow = 0;
    uint32_t frameTimeouts = 0;
  };

  UartManager();

  void begin();
  void update();

  bool sendFrame(Types::UartCommand command, uint8_t id, uint8_t value);
  bool sendButtonEvent(const Types::ButtonEvent& event);
  bool sendAck(Types::UartCommand command, uint8_t id);
  bool sendNak(Types::ErrorCode error, uint8_t id = 0);

  bool available() const;
  bool readFrame(Types::UartFrame& frame);

  bool txFull() const;
  bool rxFull() const;
  Types::ErrorCode lastError() const;
  const UartStats& stats() const;

  static uint8_t checksum(Types::UartCommand command, uint8_t id,
                          uint8_t value);
  static bool validChecksum(const Types::UartFrame& frame);

 private:
  HardwareSerial& serial_;

  Types::UartFrame txQueue_[Config::Uart::kTxQueueSize];
  Types::UartFrame rxQueue_[Config::Uart::kRxQueueSize];

  uint8_t txHead_ = 0;
  uint8_t txTail_ = 0;
  uint8_t txCount_ = 0;
  uint8_t rxHead_ = 0;
  uint8_t rxTail_ = 0;
  uint8_t rxCount_ = 0;

  Types::UartParseState parseState_ = Types::UartParseState::kWaitingHeader;
  Types::UartFrame parseFrame_;
  uint32_t lastByteMs_ = 0;
  Types::ErrorCode lastError_ = Types::ErrorCode::kNone;
  UartStats stats_;
  bool initialized_ = false;

  bool enqueueTx(const Types::UartFrame& frame);
  bool enqueueRx(const Types::UartFrame& frame);
  bool dequeueTx(Types::UartFrame& frame);

  void readSerial();
  void writeSerial();
  void parseByte(uint8_t byte, uint32_t nowMs);
  void resetParser();
  void setError(Types::ErrorCode error);

  static Types::UartFrame makeFrame(Types::UartCommand command, uint8_t id,
                                    uint8_t value);
};
