#include "modbus.h"
#include "config.h"

namespace {
  const uint16_t RESPONSE_TIMEOUT_MS = 900;

  void clearSerialInput() {
    while (Serial.available()) Serial.read();
  }
}

uint16_t modbusCrc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t pos = 0; pos < length; pos++) {
    crc ^= (uint16_t)data[pos];
    for (uint8_t i = 0; i < 8; i++) {
      if (crc & 0x0001) crc = (crc >> 1) ^ 0xA001;
      else crc >>= 1;
    }
  }
  return crc;
}

bool modbusReadHoldingRegister(uint8_t slaveId, uint16_t address,
                               uint16_t& value, String& error) {
  // Modbus RTU: [slave][03][address hi][address lo][qty hi][qty lo][CRC lo][CRC hi]
  uint8_t request[8] = {
    slaveId, 0x03,
    (uint8_t)(address >> 8), (uint8_t)(address & 0xFF),
    0x00, 0x01, 0x00, 0x00
  };

  uint16_t requestCrc = modbusCrc16(request, 6);
  request[6] = (uint8_t)(requestCrc & 0xFF);
  request[7] = (uint8_t)(requestCrc >> 8);

  clearSerialInput();
  Serial.write(request, sizeof(request));
  Serial.flush();

  uint8_t response[7];
  size_t received = 0;
  unsigned long started = millis();

  while ((millis() - started) < RESPONSE_TIMEOUT_MS && received < sizeof(response)) {
    while (Serial.available() && received < sizeof(response)) {
      response[received++] = (uint8_t)Serial.read();
    }
    yield();
  }

  if (received != sizeof(response)) {
    error = "Timeout/ resposta incompleta: " + String(received) + " de 7 bytes";
    return false;
  }

  if (response[0] != slaveId) {
    error = "Slave ID inesperado";
    return false;
  }

  if (response[1] & 0x80) {
    error = "Excecao Modbus: codigo " + String(response[2], HEX);
    return false;
  }

  if (response[1] != 0x03 || response[2] != 0x02) {
    error = "Resposta Modbus com funcao ou tamanho inesperado";
    return false;
  }

  uint16_t receivedCrc = (uint16_t)response[5] |
                         ((uint16_t)response[6] << 8);
  uint16_t calculatedCrc = modbusCrc16(response, 5);
  if (receivedCrc != calculatedCrc) {
    error = "CRC invalido na resposta Modbus";
    return false;
  }

  value = ((uint16_t)response[3] << 8) | response[4];
  return true;
}
