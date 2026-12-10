#include "conf/wifi-config.h"
#include "conf/httpclient-config.h"

#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>

#include <ESP8266WiFi.h>

#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

#define DHTPIN D4       // GPIO D4
#define DHTTYPE DHT11   // DHT 11

const unsigned long SEND_INTERVAL_MS = 60000;

DHT_Unified dht(DHTPIN, DHTTYPE);

uint32_t sensorDelayMS;

const char* ssid = STASSID;
const char* password = STAPSK;

const char* url = HTTPURL;

struct Reading {
  float temperature;
  float humidity;
  float dewPoint;
};

// Dew point in °C using the Magnus formula.
float computeDewPoint(float temperature, float humidity) {
  const float a = 17.62;
  const float b = 243.12;
  float gamma = log(humidity / 100.0) + (a * temperature) / (b + temperature);
  return (b * gamma) / (a - gamma);
}

void setupSensor() {
  dht.begin();

  // Minimum delay between sensor readings, based on sensor details (µs -> ms).
  sensor_t sensor;
  dht.temperature().getSensor(&sensor);
  sensorDelayMS = sensor.min_delay / 1000;
}

void connectWiFi() {
  Serial.printf("[WiFi] Connect to %s\n", ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("[WiFi] Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");

  Serial.println("[WiFi] Connected!");
  Serial.printf("[WiFi] IP address: %s\n", WiFi.localIP().toString().c_str());
}

// Returns false if the sensor could not be read.
bool readSensor(Reading& reading) {
  sensors_event_t temperatureEvent;
  sensors_event_t humidityEvent;
  dht.temperature().getEvent(&temperatureEvent);
  dht.humidity().getEvent(&humidityEvent);

  if (isnan(temperatureEvent.temperature) || isnan(humidityEvent.relative_humidity)) {
    Serial.println("[DHT] Error reading sensor!");
    return false;
  }

  reading.temperature = temperatureEvent.temperature;
  reading.humidity = humidityEvent.relative_humidity;
  reading.dewPoint = computeDewPoint(reading.temperature, reading.humidity);

  Serial.printf("[DHT] Temperature: %f\n", reading.temperature);
  Serial.printf("[DHT] Humidity: %f\n", reading.humidity);
  Serial.printf("[DHT] Dew Point: %f\n", reading.dewPoint);
  return true;
}

String buildJson(const Reading& reading) {
  String content = "{";
  content = content +
    "\"temperature\": " + reading.temperature + ", " +
    "\"humidity\": " + reading.humidity + ", " +
    "\"dewPoint\": " + reading.dewPoint +
    "}";
  return content;
}

void postReading(const Reading& reading) {
  WiFiClientSecure client;
  // Disable certificate verification
  client.setInsecure();

  HTTPClient https;

  String content = buildJson(reading);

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

  setupSensor();
  connectWiFi();

  Serial.println("[Init] Setup done");
}

void loop() {
  delay(sensorDelayMS);

  Reading reading;
  if (!readSensor(reading))
    return;

  // Ensure that WiFi is connected
  if (WiFi.status() != WL_CONNECTED)
    return;

  postReading(reading);

  delay(SEND_INTERVAL_MS);
}
