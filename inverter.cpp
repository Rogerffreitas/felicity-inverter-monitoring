#include "inverter.h"
#include "modbus.h"
#include "config.h"
#include <stdio.h>

bool inverterReadModel(InverterModel& model, String& error) {
  uint16_t code = 0;

  // Registrador de identificacao validado nos testes com o IVEM3024: 0xF801.
  if (!modbusReadHoldingRegister(INVERTER_SLAVE_ID, 0xF801, code, error)) {
    return false;
  }

  model.code = code;
  char hexCode[7];
  snprintf(hexCode, sizeof(hexCode), "0x%04X", code);
  model.hex = String(hexCode);

  if (code == 0x0204) {
    model.name = "IVEM3024";
  } else {
    model.name = "Desconhecido";
  }

  return true;
}
