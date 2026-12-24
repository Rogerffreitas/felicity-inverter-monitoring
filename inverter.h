#ifndef INVERTER_H
#define INVERTER_H

#include <Arduino.h>

struct InverterModel {
  uint16_t code;
  String hex;
  String name;
};

bool inverterReadModel(InverterModel& model, String& error);

#endif
