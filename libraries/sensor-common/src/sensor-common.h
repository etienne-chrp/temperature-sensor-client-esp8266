#pragma once

#include <Arduino.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>

struct Reading {
  float temperature;
  float humidity;
  float dewPoint;
};

// Dew point in °C using the Magnus formula.
float computeDewPoint(float temperature, float humidity);

// Blocks until the WiFi connection is established.
void connectWiFi(const char* ssid, const char* password);

// {"temperature": x, "humidity": y, "dewPoint": z}
String readingToJson(const Reading& reading);

class DhtSensor {
public:
  // Offsets are added to the raw readings to correct for sensor inaccuracy
  // (calibrate against a reference thermometer / hygrometer).
  DhtSensor(uint8_t pin, uint8_t type, float temperatureOffset = 0.0f, float humidityOffset = 0.0f)
      : dht_(pin, type), temperatureOffset_(temperatureOffset), humidityOffset_(humidityOffset) {}

  void begin();

  // Minimum delay between sensor readings, based on sensor details.
  uint32_t minDelayMs() const { return minDelayMs_; }

  // Returns false if the sensor could not be read.
  bool read(Reading& reading);

private:
  DHT_Unified dht_;
  uint32_t minDelayMs_ = 0;
  float temperatureOffset_;
  float humidityOffset_;
};
