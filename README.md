# Smart Farming using IoT

Two independent embedded C++ implementations for environmental monitoring and automated irrigation. The original academic report and project image are preserved.

## Architecture

```mermaid
flowchart LR
  A[DHT22 + simulated soil sensor] --> B[ESP32]
  B --> C[Serial JSON]
  B --> D[LED and buzzer]
  E[Soil sensor + digital LDR] --> F[ESP8266]
  F --> G[Pump driver and LED]
  F <-->|MQTT over TLS| H[Adafruit IO]
```

| Feature | ESP32 | ESP8266 |
|---|---|---|
| Temperature and humidity | DHT22 (DHT11 configurable) | Not implemented |
| Soil moisture | Calibrated 12-bit ADC | Calibrated 10-bit ADC |
| Alerts | LED, piezo and serial JSON | Local control |
| Irrigation and light | Not implemented | Automatic/manual/off |
| Cloud | None | Adafruit IO MQTT/TLS |
| Deep sleep | Optional | Not implemented |

## Build

Install [PlatformIO](https://platformio.org/), then run:

```sh
pio run
pio run -e esp32 -t upload
pio device monitor -b 115200
```

For ESP8266, copy `firmware/esp8266/secrets.example.h` to `secrets.h` in the same directory, provide Wi-Fi credentials, Adafruit IO username/key and the current trusted CA certificate in PEM format (use a C++ raw string literal). The TLS connection requires successful clock synchronization and validates the certificate. No credentials are needed to compile; empty configuration disables cloud connections. Run `pio run -e esp8266 -t upload`.

## Wiring

| ESP32 peripheral | GPIO |
|---|---|
| DHT22 data (pull-up for bare sensor) | 4 |
| Soil analog signal | 34 |
| LED | 2 |
| Piezo positive | 27 |

| ESP8266 peripheral | NodeMCU pin |
|---|---|
| Soil analog signal | A0 |
| Digital LDR | D1 |
| LED | D6 |
| Pump driver input | D0 |

Use common ground and compatible signal voltages; verify ADC input limits for your exact board. Never connect a motor directly to a GPIO. Use an appropriately rated driver, flyback protection, external power and a normally-off hardware interlock. Confirm active-high polarity before connecting any pump. This prototype is not a certified unattended irrigation controller.

## Control and calibration

ESP32 wet/dry ADC defaults are 800/3000. ESP8266 defaults are 0/1023; measure actual wet/dry readings before deployment. The conversion clamps to 0–100%. Shared thresholds are in `include/control.h`: temperature above 35 C, humidity below 30%, soil below 35%. Invalid DHT readings are flagged separately and serialized as null. ESP32 samples every 2.5 seconds; alert tone is nonblocking. Set build flag `-DFARM_DHT_TYPE=DHT11` for physical DHT11 hardware, or `-DFARM_SLEEP_SECONDS=10` for optional sleep (alerts are disabled before sleep).

ESP8266 starts with pump OFF, then evaluates local automatic demand: below 37% starts, above 38% stops, between thresholds retains state. Cloud commands on feeds `pump` and `led` accept AUTO, MANUAL (initially off), ON (manual on), OFF. Manual ON expires after 30 seconds or loss of MQTT; automatic control continues offline. Pump demand is limited to 60 seconds with 30 seconds cooldown. Reconnect attempts are spaced apart and skipped while pumping. Network calls are not hard real-time; hardware interlocks are essential. A disconnected analog sensor may still produce plausible values, so software range checks alone cannot establish sensor health.

Create Adafruit IO feed keys `agriculturedata`, `pump`, `led`. Moisture is published to the first every 15 seconds while connected. Configure a gauge and text controls on an Adafruit IO dashboard; avoid retained ON commands. Historical credentials may remain in Git history: revoke/rotate any previously committed keys and passwords.

## Simulation and telemetry

Build ESP32 with `pio run -e esp32`, install the Wokwi VS Code extension, and start simulation using the root `diagram.json` and `wokwi.toml`. DHT22 replaces the original DHT11 in simulation because it is a documented Wokwi component; the potentiometer is a soil proxy. Adjust temperature, humidity and potentiometer; observe the serial monitor.

Example serial JSON (illustrative, not a captured measurement):

```json
{"temp_c":28.00,"humidity":55.00,"soil_pct":48.0,"soil_raw":1944,"sensor_error":false,"alert":false}
```

Open [the standalone dashboard](docs/index.html) locally in a browser. To publish it, enable GitHub Pages from main /docs after merging. It is an interactive simulation, not a live cloud dashboard.

## Tests

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_control.cpp -o /tmp/farm-tests
/tmp/farm-tests
pio run
```

CI builds both targets and runs host-side tests for calibration, alert validation, hysteresis and control modes. Wokwi execution, cloud authentication, pump behavior and physical measurements require separate validation.

## Original project

[Academic report](18BCE2199_IoT_PROJECT.pdf) | [Project image](IoT.png)

![Original project image](IoT.png)

The original report is retained without alteration. The modern firmware is a separate revision; no new measured accuracy, water savings or production deployment is claimed.
