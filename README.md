# temperature-sensor-client-esp8266
Send temperature and humidity from an ESP8266 microcontroller to an API


## Sketches

- `temperature-sensor-client`: POST readings as JSON to an HTTPS URL.
- `temperature-sensor-home-assistant-mqtt`: publish readings to MQTT with Home Assistant discovery.

Shared code (WiFi, DHT reading, dew point, JSON) lives in `libraries/sensor-common`. The VS Code Arduino extension only looks in the sketchbook, so link it there once:

    ln -s "$PWD/libraries/sensor-common" ~/Arduino/libraries/sensor-common

Or, with `arduino-cli`, point the compiler at it directly:

    arduino-cli compile --libraries ./libraries --fqbn esp8266:esp8266:nodemcuv2 temperature-sensor-client

The MQTT sketch additionally needs the `Adafruit MQTT Library`.
