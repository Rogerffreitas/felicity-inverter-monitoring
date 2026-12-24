#ifndef MODBUS_H
#define MODBUS_H

#include <Arduino.h>

bool modbusReadHoldingRegister(uint8_t slaveId, uint16_t address,
                               uint16_t& value, String& error);
uint16_t modbusCrc16(const uint8_t* data, size_t length);

#endif
