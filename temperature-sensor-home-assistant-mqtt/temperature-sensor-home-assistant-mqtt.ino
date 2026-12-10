#include "conf/wifi-config.h"
#include "conf/mqtt-config.h"
#include "conf/sensor-config.h"

#include <sensor-common.h>

#include <ESP8266WiFi.h>
#include <Adafruit_MQTT.h>
#include <Adafruit_MQTT_Client.h>

#define DHTPIN D4       // GPIO D4
#define DHTTYPE DHT11   // DHT 11

const unsigned long SEND_INTERVAL_MS = 60000;

DhtSensor sensor(DHTPIN, DHTTYPE, TEMPERATURE_OFFSET, HUMIDITY_OFFSET);

const char* ssid = STASSID;
const char* password = STAPSK;

const char* STATE_TOPIC = "home/" MQTT_DEVICE_ID "/state";

WiFiClient wifiClient;
// 1024 byte packet buffer: the discovery payloads are close to the 512 byte default
Adafruit_MQTT_Client mqtt(&wifiClient, MQTT_HOST, MQTT_PORT, MQTT_DEVICE_ID, MQTT_USER, MQTT_PASSWORD, 1024);

void connectMqtt() {
  if (mqtt.connected())
    return;

  int8_t ret;
  while ((ret = mqtt.connect()) != 0) {
    Serial.printf("[MQTT] Connect to %s:%d failed: %s, retry in 5s\n",
                  MQTT_HOST, MQTT_PORT, String(mqtt.connectErrorString(ret)).c_str());
    mqtt.disconnect();
    delay(5000);
  }
  Serial.println("[MQTT] Connected!");
}

// Home Assistant MQTT discovery: one retained config message per measurement.
void publishDiscovery(const char* key, const char* name, const char* deviceClass, const char* unit) {
  String topic = String("homeassistant/sensor/") + MQTT_DEVICE_ID + "/" + key + "/config";
  String payload = String("{") +
    "\"name\": \"" + name + "\", " +
    "\"unique_id\": \"" + MQTT_DEVICE_ID + "_" + key + "\", " +
    "\"state_topic\": \"" + STATE_TOPIC + "\", " +
    "\"value_template\": \"{{ value_json." + key + " }}\", " +
    "\"device_class\": \"" + deviceClass + "\", " +
    "\"unit_of_measurement\": \"" + unit + "\", " +
    "\"device\": {\"identifiers\": [\"" + MQTT_DEVICE_ID + "\"], \"name\": \"" + MQTT_DEVICE_ID + "\"}" +
    "}";
  mqtt.publish(topic.c_str(), payload.c_str(), 0, true); // retained
}

void publishAllDiscovery() {
  publishDiscovery("temperature", "Temperature", "temperature", "°C");
  publishDiscovery("humidity", "Humidity", "humidity", "%");
  publishDiscovery("dewPoint", "Dew Point", "temperature", "°C");
}

void publishReading(const Reading& reading) {
  String content = readingToJson(reading);
  Serial.printf("[MQTT] Publish %s: %s\n", STATE_TOPIC, content.c_str());
  if (!mqtt.publish(STATE_TOPIC, content.c_str())) {
    Serial.println("[MQTT] Publish failed");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("");

  sensor.begin();
  connectWiFi(ssid, password);

  connectMqtt();
  publishAllDiscovery();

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

  connectMqtt();
  publishReading(reading);

  delay(SEND_INTERVAL_MS);
}
