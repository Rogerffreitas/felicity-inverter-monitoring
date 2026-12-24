#include "firebase_auth.h"
#include "config.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>

namespace {
  const unsigned long HTTP_TIMEOUT_MS = 15000;
  String idToken;
  String refreshToken;
  unsigned long tokenExpiresAt = 0;

  String escapeJson(const String& value) {
    String escaped = value;
    escaped.replace("\\", "\\\\");
    escaped.replace("\"", "\\\"");
    escaped.replace("\n", "\\n");
    escaped.replace("\r", "\\r");
    escaped.replace("\t", "\\t");
    return escaped;
  }

  String urlEncode(const String& value) {
    const char hex[] = "0123456789ABCDEF";
    String encoded;
    for (size_t i = 0; i < value.length(); i++) {
      uint8_t c = (uint8_t)value[i];
      if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '-' || c == '_' ||
          c == '.' || c == '~') encoded += (char)c;
      else {
        encoded += '%';
        encoded += hex[(c >> 4) & 0x0F];
        encoded += hex[c & 0x0F];
      }
    }
    return encoded;
  }

  String jsonString(const String& json, const char* field) {
    String key = "\"" + String(field) + "\"";
    int pos = json.indexOf(key);
    if (pos < 0) return "";
    pos = json.indexOf(':', pos + key.length());
    if (pos < 0) return "";
    pos++;
    while (pos < (int)json.length() &&
           (json[pos] == ' ' || json[pos] == '\n' || json[pos] == '\r')) pos++;
    if (pos >= (int)json.length() || json[pos] != '"') return "";
    pos++;

    String result;
    bool escaped = false;
    for (int i = pos; i < (int)json.length(); i++) {
      char c = json[i];
      if (escaped) { result += c; escaped = false; }
      else if (c == '\\') escaped = true;
      else if (c == '"') return result;
      else result += c;
    }
    return "";
  }

  bool postAuth(const String& url, const String& contentType,
                const String& payload, String& response) {
    if (WiFi.status() != WL_CONNECTED) return false;
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(HTTP_TIMEOUT_MS);

    HTTPClient https;
    https.setTimeout(HTTP_TIMEOUT_MS);
    if (!https.begin(client, url)) return false;
    https.addHeader("Content-Type", contentType);
    int code = https.POST(payload);
    response = (code > 0) ? https.getString() : https.errorToString(code);
    https.end();
    yield();
    return code >= 200 && code < 300;
  }

  void updateExpiry(const String& expiresIn) {
    unsigned long seconds = expiresIn.length() ? expiresIn.toInt() : 3600UL;
    tokenExpiresAt = millis() + seconds * 1000UL;
  }

  bool refreshFirebaseToken() {
    if (refreshToken.length() == 0) return false;
    String url = String("https://securetoken.googleapis.com/v1/token?key=") + FIREBASE_API_KEY;
    String payload = "grant_type=refresh_token&refresh_token=" + urlEncode(refreshToken);
    String response;
    if (!postAuth(url, "application/x-www-form-urlencoded", payload, response)) return false;

    String newId = jsonString(response, "id_token");
    String newRefresh = jsonString(response, "refresh_token");
    if (newId.length() == 0) return false;
    idToken = newId;
    if (newRefresh.length()) refreshToken = newRefresh;
    updateExpiry(jsonString(response, "expires_in"));
    return true;
  }
}

bool firebaseLogin() {
  String url = String("https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=") + FIREBASE_API_KEY;
  String payload = "{\"email\":\"" + escapeJson(FIREBASE_USER_EMAIL) +
                   "\",\"password\":\"" + escapeJson(FIREBASE_USER_PASSWORD) +
                   "\",\"returnSecureToken\":true}";
  String response;
  if (!postAuth(url, "application/json", payload, response)) {
    idToken = "";
    refreshToken = "";
    return false;
  }

  idToken = jsonString(response, "idToken");
  refreshToken = jsonString(response, "refreshToken");
  if (idToken.length() == 0 || refreshToken.length() == 0) {
    idToken = "";
    refreshToken = "";
    return false;
  }
  updateExpiry(jsonString(response, "expiresIn"));
  return true;
}

bool firebaseEnsureToken() {
  if (idToken.length() > 0 &&
      (long)(millis() - (tokenExpiresAt - 60000UL)) < 0) return true;
  if (refreshFirebaseToken()) return true;
  idToken = "";
  refreshToken = "";
  return firebaseLogin();
}

const String& firebaseGetIdToken() { return idToken; }
void firebaseInvalidateIdToken() { idToken = ""; }
