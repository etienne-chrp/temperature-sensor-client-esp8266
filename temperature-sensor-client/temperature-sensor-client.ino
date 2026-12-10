#include "conf/wifi-config.h"
#include "conf/httpclient-config.h"
#include "conf/sensor-config.h"

#include <sensor-common.h>

#include <ESP8266WiFi.h>

#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

#define DHTPIN D4       // GPIO D4
#define DHTTYPE DHT11   // DHT 11

const unsigned long SEND_INTERVAL_MS = 60000;

DhtSensor sensor(DHTPIN, DHTTYPE, TEMPERATURE_OFFSET, HUMIDITY_OFFSET);

const char* ssid = STASSID;
const char* password = STAPSK;

const char* url = HTTPURL;

void postReading(const Reading& reading) {
  WiFiClientSecure client;
  // Disable certificate verification
  client.setInsecure();

  HTTPClient https;

  String content = readingToJson(reading);

  Serial.printf("[HTTP] Send POST: %s\n", url);

  https.begin(client, url);
  https.addHeader("Content-Type", "application/json");
  int httpCode = https.POST(content);

  // httpCode will be negative on error
  if (httpCode > 0) {
    Serial.printf("[HTTP] Response code: %d\n", httpCode);

    if (httpCode == HTTP_CODE_OK) {
      String response = https.getString();
      Serial.printf("[HTTP] Response content: %s\n", response.c_str());
    }
  }
  else {
    Serial.printf("[HTTP] Request failed: %s\n", https.errorToString(httpCode).c_str());
  }

  https.end();
}

void setup() {
  Serial.begin(115200);
  Serial.println("");

  sensor.begin();
  connectWiFi(ssid, password);

  Serial.println("[Init] Setup done");
}

void loop() {
  delay(sensor.minDelayMs());

  Reading reading;
  if (!sensor.read(reading))
    return;

  // Ensure that WiFi is connected
  if (WiFi.status() != WL_CONNECTED)
    return;

  postReading(reading);

  delay(SEND_INTERVAL_MS);
}
