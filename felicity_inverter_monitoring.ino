#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>
#include <time.h>

#include "config.h"
#include "modbus.h"
#include "inverter.h"
#include "firebase.h"

namespace {
  const char* WIFI_PORTAL_SSID = "AP-IVEM3024";
  const char* OTA_HOSTNAME = "felicity-ivem3024";

  unsigned long lastReadAt = 0;
  bool firstReadDone = false;

  String jsonEscape(const String& input) {
    String out;
    for (size_t i = 0; i < input.length(); i++) {
      char c = input[i];
      if (c == '\\' || c == '"') {
        out += '\\';
        out += c;
      } else if (c == '\n') {
        out += "\\n";
      } else if (c == '\r') {
        out += "\\r";
      } else if (c == '\t') {
        out += "\\t";
      } else {
        out += c;
      }
    }
    return out;
  }

  String modelPath() {
    return String("/devices/") + DEVICE_ID + "/inverter/model.json";
  }

  unsigned long currentUnixTime() {
    time_t now = time(nullptr);
    return (now > 100000) ? (unsigned long)now : 0;
  }

  void setupWifiAndOta() {
    WiFi.mode(WIFI_STA);
    WiFiManager wifiManager;
    wifiManager.setDebugOutput(false);
    wifiManager.setConfigPortalTimeout(180);

    if (!wifiManager.autoConnect(WIFI_PORTAL_SSID)) {
      delay(1000);
      ESP.restart();
    }

    ArduinoOTA.setHostname(OTA_HOSTNAME);
    ArduinoOTA.begin();
  }

  void sendReadError(const String& error) {
    String payload = "{\\"status\\":\\"read_error\\",\\"error\\":\\"" +
                     jsonEscape(error) + "\\",\\"last_attempt\\":" +
                     String(currentUnixTime()) + "}";
    String response;
    firebaseReq("PATCH", modelPath().c_str(), payload, response);
  }

  void readAndSendModel() {
    InverterModel model;
    String error;

    if (!inverterReadModel(model, error)) {
      sendReadError(error);
      return;
    }

    String payload = "{";
    payload += "\\"model\\":\\"" + model.name + "\\",";
    payload += "\\"model_code\\":" + String(model.code) + ",";
    payload += "\\"model_hex\\":\\"" + model.hex + "\\",";
    payload += "\\"status\\":\\"online\\",";
    payload += "\\"last_update\\":" + String(currentUnixTime());
    payload += "}";

    String response;
    firebaseReq("PUT", modelPath().c_str(), payload, response);
  }
}

void setup() {
  // GPIO1 (TX) e GPIO3 (RX) sao a UART Modbus ligada ao MAX3232.
  // Nao usar Serial.print/println: isso enviaria texto ao barramento do inversor.
  Serial.setDebugOutput(false);
  Serial.begin(MODBUS_BAUD_RATE, SERIAL_8N1);
  delay(250);

  setupWifiAndOta();
  configTime(GMT_OFFSET_SECONDS, DAYLIGHT_OFFSET_SECONDS,
             "pool.ntp.org", "time.nist.gov");

  unsigned long started = millis();
  while (time(nullptr) < 100000 && millis() - started < 10000) {
    ArduinoOTA.handle();
    delay(100);
  }

  readAndSendModel();
  lastReadAt = millis();
  firstReadDone = true;
}

void loop() {
  ArduinoOTA.handle();

  if (!firstReadDone || (millis() - lastReadAt >= READ_INTERVAL_MS)) {
    readAndSendModel();
    lastReadAt = millis();
    firstReadDone = true;
  }

  delay(10);
}
