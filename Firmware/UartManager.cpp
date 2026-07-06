#include "UartManager.h"

UartManager::UartManager() : serial_(Serial2) {}

void UartManager::begin() {
  serial_.begin(Config::Uart::kBaudRate, SERIAL_8N1, Config::Uart::kRxPin,
                Config::Uart::kTxPin);

  txHead_ = 0;
  txTail_ = 0;
  txCount_ = 0;
  rxHead_ = 0;
  rxTail_ = 0;
  rxCount_ = 0;
  stats_ = UartStats{};
  lastError_ = Types::ErrorCode::kNone;
  resetParser();
  initialized_ = true;
}

void UartManager::update() {
  if (!initialized_) {
    begin();
  }

  readSerial();
  writeSerial();
}

bool UartManager::sendFrame(Types::UartCommand command, uint8_t id,
                            uint8_t value) {
  return enqueueTx(makeFrame(command, id, value));
}

bool UartManager::sendButtonEvent(const Types::ButtonEvent& event) {
  if (!Types::isValid(event.id) ||
      event.type == Types::ButtonEventType::kNone) {
    return false;
  }

  return sendFrame(Types::UartCommand::kButtonEvent, Types::toIndex(event.id),
                   static_cast<uint8_t>(event.type));
}

bool UartManager::sendAck(Types::UartCommand command, uint8_t id) {
  return sendFrame(Types::UartCommand::kAck, id, static_cast<uint8_t>(command));
}

bool UartManager::sendNak(Types::ErrorCode error, uint8_t id) {
  return sendFrame(Types::UartCommand::kNak, id, static_cast<uint8_t>(error));
}

bool UartManager::available() const {
  return rxCount_ > 0;
}

bool UartManager::readFrame(Types::UartFrame& frame) {
  if (!available()) {
    return false;
  }

  frame = rxQueue_[rxTail_];
  rxTail_ = static_cast<uint8_t>((rxTail_ + 1) % Config::Uart::kRxQueueSize);
  --rxCount_;
  return true;
}

bool UartManager::txFull() const {
  return txCount_ >= Config::Uart::kTxQueueSize;
}

bool UartManager::rxFull() const {
  return rxCount_ >= Config::Uart::kRxQueueSize;
}

Types::ErrorCode UartManager::lastError() const {
  return lastError_;
}

const UartManager::UartStats& UartManager::stats() const {
  return stats_;
}

uint8_t UartManager::checksum(Types::UartCommand command, uint8_t id,
                              uint8_t value) {
  return static_cast<uint8_t>(static_cast<uint8_t>(command) ^ id ^ value);
}

bool UartManager::validChecksum(const Types::UartFrame& frame) {
  return frame.header == Config::Uart::kFrameHeader &&
         frame.crc == checksum(frame.command, frame.id, frame.value);
}

bool UartManager::enqueueTx(const Types::UartFrame& frame) {
  if (txFull()) {
    ++stats_.txOverflow;
    setError(Types::ErrorCode::kTxQueueOverflow);
    return false;
  }

  txQueue_[txHead_] = frame;
  txHead_ = static_cast<uint8_t>((txHead_ + 1) % Config::Uart::kTxQueueSize);
  ++txCount_;
  return true;
}

bool UartManager::enqueueRx(const Types::UartFrame& frame) {
  if (rxFull()) {
    ++stats_.rxOverflow;
    setError(Types::ErrorCode::kRxQueueOverflow);
    sendNak(Types::ErrorCode::kRxQueueOverflow, frame.id);
    return false;
  }

  rxQueue_[rxHead_] = frame;
  rxHead_ = static_cast<uint8_t>((rxHead_ + 1) % Config::Uart::kRxQueueSize);
  ++rxCount_;
  return true;
}

bool UartManager::dequeueTx(Types::UartFrame& frame) {
  if (txCount_ == 0) {
    return false;
  }

  frame = txQueue_[txTail_];
  txTail_ = static_cast<uint8_t>((txTail_ + 1) % Config::Uart::kTxQueueSize);
  --txCount_;
  return true;
}

void UartManager::readSerial() {
  const uint32_t nowMs = millis();

  if (parseState_ != Types::UartParseState::kWaitingHeader &&
      static_cast<uint32_t>(nowMs - lastByteMs_) >
          Config::Uart::kFrameTimeoutMs) {
    setError(Types::ErrorCode::kUartTimeout);
    ++stats_.frameTimeouts;
    resetParser();
  }

  while (serial_.available() > 0) {
    parseByte(static_cast<uint8_t>(serial_.read()), millis());
  }
}

void UartManager::writeSerial() {
  Types::UartFrame frame;

  while (txCount_ > 0 && serial_.availableForWrite() >= Config::Uart::kFrameSize) {
    if (!dequeueTx(frame)) {
      return;
    }

    serial_.write(frame.header);
    serial_.write(static_cast<uint8_t>(frame.command));
    serial_.write(frame.id);
    serial_.write(frame.value);
    serial_.write(frame.crc);
    ++stats_.framesSent;
  }
}

void UartManager::parseByte(uint8_t byte, uint32_t nowMs) {
  lastByteMs_ = nowMs;

  switch (parseState_) {
    case Types::UartParseState::kWaitingHeader:
      if (byte == Config::Uart::kFrameHeader) {
        parseFrame_ = Types::UartFrame{};
        parseFrame_.header = byte;
        parseState_ = Types::UartParseState::kReadingCommand;
      }
      break;

    case Types::UartParseState::kReadingCommand:
      parseFrame_.command = static_cast<Types::UartCommand>(byte);
      parseState_ = Types::UartParseState::kReadingId;
      break;

    case Types::UartParseState::kReadingId:
      parseFrame_.id = byte;
      parseState_ = Types::UartParseState::kReadingValue;
      break;

    case Types::UartParseState::kReadingValue:
      parseFrame_.value = byte;
      parseState_ = Types::UartParseState::kReadingCrc;
      break;

    case Types::UartParseState::kReadingCrc:
      parseFrame_.crc = byte;

      if (validChecksum(parseFrame_)) {
        enqueueRx(parseFrame_);
        ++stats_.framesReceived;

        if (parseFrame_.command == Types::UartCommand::kAck) {
          ++stats_.ackReceived;
        } else if (parseFrame_.command == Types::UartCommand::kNak) {
          ++stats_.nakReceived;
        }

        if (parseFrame_.command != Types::UartCommand::kAck &&
            parseFrame_.command != Types::UartCommand::kNak) {
          sendAck(parseFrame_.command, parseFrame_.id);
        }
      } else {
        setError(Types::ErrorCode::kCrcMismatch);
        ++stats_.crcErrors;
        sendNak(Types::ErrorCode::kCrcMismatch, parseFrame_.id);
      }

      resetParser();
      break;

    default:
      resetParser();
      break;
  }
}

void UartManager::resetParser() {
  parseState_ = Types::UartParseState::kWaitingHeader;
  parseFrame_ = Types::UartFrame{};
  lastByteMs_ = millis();
}

void UartManager::setError(Types::ErrorCode error) {
  lastError_ = error;
}

Types::UartFrame UartManager::makeFrame(Types::UartCommand command, uint8_t id,
                                        uint8_t value) {
  Types::UartFrame frame;
  frame.header = Config::Uart::kFrameHeader;
  frame.command = command;
  frame.id = id;
  frame.value = value;
  frame.crc = checksum(command, id, value);
  return frame;
}
