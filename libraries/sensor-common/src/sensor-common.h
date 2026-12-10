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
  DhtSensor(uint8_t pin, uint8_t type) : dht_(pin, type) {}

  void begin();

  // Minimum delay between sensor readings, based on sensor details.
  uint32_t minDelayMs() const { return minDelayMs_; }

  // Returns false if the sensor could not be read.
  bool read(Reading& reading);

private:
  DHT_Unified dht_;
  uint32_t minDelayMs_ = 0;
};
