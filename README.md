# temperature-sensor-client-esp8266
Send temperature and humidity from an ESP8266 microcontroller to an API


## Sketches

- `temperature-sensor-client`: POST readings as JSON to an HTTPS URL.
- `temperature-sensor-home-assistant-mqtt`: publish readings to MQTT with Home Assistant discovery.

Shared code (WiFi, DHT reading, dew point, JSON) lives in `libraries/sensor-common`. The VS Code Arduino extension only looks in the sketchbook, so link it there once:

    ln -s "$PWD/libraries/sensor-common" ~/Arduino/libraries/sensor-common

Or, with `arduino-cli`, point the compiler at it directly:

    arduino-cli compile --libraries ./libraries --fqbn esp8266:esp8266:nodemcuv2 temperature-sensor-client

## Required libraries

Install via the Arduino Library Manager (or `arduino-cli lib install`):

- [ESP8266 Arduino core](https://github.com/esp8266/Arduino) (`ESP8266WiFi`, `ESP8266HTTPClient`)
- [DHT sensor library](https://github.com/adafruit/DHT-sensor-library)
- [Adafruit Unified Sensor](https://github.com/adafruit/Adafruit_Sensor)
- [Adafruit MQTT Library](https://github.com/adafruit/Adafruit_MQTT_Library) (MQTT sketch only)

## Calibration

The DHT sensor can be off from reality. To correct it:

1. Leave the sensor next to a trustworthy reference thermometer/hygrometer for about 30 minutes, away from drafts, sun and heat sources.
2. Compare the sensor reading (serial monitor, `[DHT] Temperature` / `[DHT] Humidity`) with the reference.
3. Set the difference (reference - sensor) in the sketch's `conf/sensor-config.h`. Negative values are fine:

       #define TEMPERATURE_OFFSET -1.5f  // °C, sensor reads 1.5 too high
       #define HUMIDITY_OFFSET    +4.0f  // %RH, sensor reads 4 too low

4. Re-flash the sketch.
