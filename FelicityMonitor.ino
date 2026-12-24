#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <WiFiManager.h>
#include <time.h>
#include <stdio.h>

#include "config.h"
#include "modbus.h"
#include "inverter.h"
#include "firebase.h"

namespace {
  const char* WIFI_PORTAL_SSID = "AP-IVEM3024";
  const char* OTA_HOSTNAME = "felicity-ivem3024";
  const uint16_t MODEL_REGISTER = 0xF801;

  unsigned long lastReadAt = 0;
  bool firstReadDone = false;

  String jsonEscape(const String& input) {
    String out;
    for (size_t i = 0; i < input.length(); i++) {
      char c = input[i];
      if (c == '\\' || c == '"') out += '\\';
      if (c == '\n') out += "\\n";
      else if (c == '\r') out += "\\r";
      else out += c;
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
    String payload = "{\"status\":\"read_error\",\"error\":\"" + error +
                     "\",\"last_attempt\":" + String(currentUnixTime()) + "}";
    String response;
    int code = firebaseReq("PATCH", modelPath().c_str(), payload, response);
    Serial.printf("Firebase erro leitura: HTTP %d - %s\n", code, response.c_str());
  }

  void readAndSendModel() {
    InverterModel model;
    String error;

    if (!inverterReadModel(model, error)) {
      sendReadError(error);
      return;
    }

    unsigned long timestamp = currentUnixTime();
    String payload = "{";
    payload += "\"model\":\"" + model.name + "\",";
    payload += "\"model_code\":" + String(model.code) + ",";
    payload += "\"model_hex\":\"" + model.hex + "\",";
    payload += "\"status\":\"online\",";
    payload += "\"last_update\":" + String(timestamp);
    payload += "}";

    String response;
    int code = firebaseReq("PUT", modelPath().c_str(), payload, response);
    Serial.printf("Modelo %s (%s), Firebase HTTP %d\n",
                  model.name.c_str(), model.hex.c_str(), code);
    if (code < 200 || code >= 300) {
      Serial.println("Falha Firebase: " + response);
    } else {
      Serial.println("Modelo enviado ao Firebase.");
    }
  }
}

void setup() {
  // A UART do ESP-01 (GPIO1 TX / GPIO3 RX) comunica com o MAX3232.
  Serial.setDebugOutput(false);
  Serial.begin(MODBUS_BAUD_RATE, SERIAL_8N1);
  delay(250);

  setupWifiAndOta();
  configTime(GMT_OFFSET_SECONDS, DAYLIGHT_OFFSET_SECONDS,
             "pool.ntp.org", "time.nist.gov");

  // Aguarda brevemente a sincronizacao do relogio, sem bloquear indefinidamente.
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
