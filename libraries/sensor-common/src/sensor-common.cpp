#include "sensor-common.h"

#include <ESP8266WiFi.h>

float computeDewPoint(float temperature, float humidity) {
  const float a = 17.62;
  const float b = 243.12;
  float gamma = log(humidity / 100.0) + (a * temperature) / (b + temperature);
  return (b * gamma) / (a - gamma);
}

void connectWiFi(const char* ssid, const char* password) {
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

String readingToJson(const Reading& reading) {
  String content = "{";
  content = content +
    "\"temperature\": " + reading.temperature + ", " +
    "\"humidity\": " + reading.humidity + ", " +
    "\"dewPoint\": " + reading.dewPoint +
    "}";
  return content;
}

void DhtSensor::begin() {
  dht_.begin();

  // µs -> ms
  sensor_t sensor;
  dht_.temperature().getSensor(&sensor);
  minDelayMs_ = sensor.min_delay / 1000;
}

bool DhtSensor::read(Reading& reading) {
  sensors_event_t temperatureEvent;
  sensors_event_t humidityEvent;
  dht_.temperature().getEvent(&temperatureEvent);
  dht_.humidity().getEvent(&humidityEvent);

  if (isnan(temperatureEvent.temperature) || isnan(humidityEvent.relative_humidity)) {
    Serial.println("[DHT] Error reading sensor!");
    return false;
  }

  reading.temperature = temperatureEvent.temperature + temperatureOffset_;
  reading.humidity = constrain(humidityEvent.relative_humidity + humidityOffset_, 0.0f, 100.0f);
  reading.dewPoint = computeDewPoint(reading.temperature, reading.humidity);

  Serial.printf("[DHT] Temperature: %f\n", reading.temperature);
  Serial.printf("[DHT] Humidity: %f\n", reading.humidity);
  Serial.printf("[DHT] Dew Point: %f\n", reading.dewPoint);
  return true;
}
