# ESP8266 + Arduino UNO Water Pressure Monitor Firmware

Firmware for monitoring 4-channel water pressure sensors using Arduino UNO and ESP8266 bridge to Home Assistant via ESPHome.

## Hardware

**Components:**
- Arduino UNO
- ESP8266 (ESP-12E, XBee form factor)
- 4× Pressure transducers (0-5V analog output)
- UART connection between Arduino and ESP8266

**Wiring:**
```
Arduino A0 → Tank Pressure Sensor (0-5V)
Arduino A1 → Line Pressure Sensor (0-5V)
Arduino A2 → Prefilter Pressure Sensor (0-5V)
Arduino A3 → Postfilter Pressure Sensor (0-5V)
Arduino GND → Sensor Power Supply GND  ⚠️ CRITICAL!
Arduino TX → ESP8266 RX (115200 baud)
Arduino USB → Power (5V)

ESP8266 RX → Arduino TX
ESP8266 GND → Arduino GND
ESP8266 → WiFi → Home Assistant
```

## System Architecture

```
┌─────────────────────────┐
│    Pressure Sensors     │
│   (0-5V analog output)  │
│  Tank, Line, Pre, Post  │
└──────────┬──────────────┘
           │ Analog (A0-A3)
           ↓
┌─────────────────────────┐
│     Arduino UNO         │
│  - Reads 4 channels     │
│  - Converts to volts    │
│  - Sends CSV via UART   │
└──────────┬──────────────┘
           │ UART 115200
           ↓
┌─────────────────────────┐
│     ESP8266 (ESP-12E)   │
│  - Receives CSV         │
│  - Parses voltages      │
│  - WiFi → Home Assist.  │
│  - Ships to Datadog     │
└─────────────────────────┘
```

## Quick Start

### 1. Arduino UNO

**Upload Firmware:**
```bash
# Open Arduino IDE
# File → Open → firmware/arduino/uno_analog4_production.ino
# Tools → Board → Arduino UNO
# Tools → Port → (select your port)
# Upload
```

**Serial Output (115200 baud):**
```
timestamp_ms,A0_raw,A1_raw,A2_raw,A3_raw,V0,V1,V2,V3
1000,285,950,680,690,1.398,4.657,3.335,3.384
2000,286,951,681,690,1.403,4.662,3.340,3.384
```

**Features:**
- Samples all 4 channels @ 1 Hz
- 8-sample averaging per channel
- Increased settling delays to prevent crosstalk
- CSV format for easy parsing

### 2. ESP8266 (ESPHome)

**Prerequisites:**
```bash
pip3 install esphome
```

**Configuration:**

Create `firmware/esphome/secrets.yaml`:
```yaml
wifi_ssid: "YourWiFiSSID"
wifi_password: "YourPassword"
ota_password: "YourOTAPassword"
```

**Compile & Upload:**
```bash
cd firmware/esphome
esphome run esp8266_xbee_uno_bridge.yaml
```

**Features:**
- Parses Arduino CSV via UART
- Creates 4 Home Assistant sensors:
  - `sensor.tank_voltage_a0`
  - `sensor.line_voltage_a1`
  - `sensor.prefilter_voltage_a2`
  - `sensor.postfilter_voltage_a3`
- Ships metrics to DogStatsD/Datadog
- Web interface (port 80)
- OTA updates
- Configurable via Home Assistant UI

### 3. Home Assistant Integration

**Auto-Discovery:**

ESP8266 will appear automatically in Home Assistant via ESPHome integration.

**Voltage to PSI Conversion:**

Add to Home Assistant `configuration.yaml`:
```yaml
template:
  - sensor:
      - name: "Tank Pressure PSI"
        unit_of_measurement: "PSI"
        state: "{{ (states('sensor.tank_voltage_a0') | float * 0.847) | round(2) }}"
      
      - name: "Line Pressure PSI"
        unit_of_measurement: "PSI"
        state: "{{ (states('sensor.line_voltage_a1') | float * 16.077) | round(2) }}"
      
      - name: "Prefilter Pressure PSI"
        unit_of_measurement: "PSI"
        state: "{{ (states('sensor.prefilter_voltage_a2') | float * 16.820) | round(2) }}"
      
      - name: "Postfilter Pressure PSI"
        unit_of_measurement: "PSI"
        state: "{{ (states('sensor.postfilter_voltage_a3') | float * 16.007) | round(2) }}"
```

## Calibration

### Voltage Reference Calibration

**Problem:** Arduino assumes Vcc = 5.000V, but actual voltage may differ (4.7-5.3V typical).

**Solution:**
1. Measure actual voltage between Arduino's 5V pin and GND with multimeter
2. Update `ADC_REF_VOLT` in Arduino sketch:
   ```cpp
   static const float ADC_REF_VOLT = 4.92f;  // Your measured value
   ```
3. Re-upload firmware

### PSI Calibration

**Measure actual pressure with gauge:**
1. Apply known pressure to sensor
2. Read voltage from Home Assistant
3. Calculate multiplier: `actual_PSI / voltage`
4. Update template sensor formula

**Example:**
- Sensor at 80 PSI
- Home Assistant shows 4.98V
- Multiplier = 80 / 4.98 = 16.064
- Update: `state: "{{ (voltage | float * 16.064) | round(2) }}"`

## Diagnostic Tools

### Scan All Pins

**Use:** `firmware/arduino/uno_analog4_scan_all_pins.ino`

**Purpose:** Diagnose which Arduino pin each sensor is connected to

Outputs all 6 analog pins (A0-A5) with voltages, making it easy to identify connections by comparing multimeter readings to serial output.

## Troubleshooting

### All Voltages Stuck at ~1.37V

**Cause:** Missing common ground between Arduino and sensor power supply

**Fix:** Connect sensor power supply GND to Arduino GND pin

### Voltages Changing Together (Crosstalk)

**Cause:** ADC multiplexer not settling between channels

**Fix:** Already implemented in production firmware:
- Discard first read after channel switch
- 500µs delay between samples
- 5ms delay between channels

### ESP8266 Not Receiving Data

**Check:**
1. UART wiring (TX → RX)
2. Baud rate (115200)
3. Common ground between Arduino and ESP8266
4. Arduino serial monitor shows CSV output

**Debug ESP8266:**
```bash
esphome logs esp8266_xbee_uno_bridge.yaml
```

Look for log lines:
```
[uart] CSV: 1000,285,950,680,690,1.398,4.657,3.335,3.384
[parse] Field 5 (V0) = 1.398 -> 1.398
[publish] Tank=1.398 Line=4.657 Prefilter=3.335 Postfilter=3.384
```

## Datadog Integration

**Metrics shipped every 15 seconds:**
```
iot.pressure{location:tank,channel:vi1,host:esp8266-xbee-uno-bridge}
iot.pressure{location:line,channel:vi2,host:esp8266-xbee-uno-bridge}
iot.pressure{location:prefilter,channel:vi3,host:esp8266-xbee-uno-bridge}
iot.pressure{location:postfilter,channel:vi4,host:esp8266-xbee-uno-bridge}
iot.uptime{source:esp,host:esp8266-xbee-uno-bridge}
```

**Configure DogStatsD host in Home Assistant:**
- Entity: `text.dogstatsd_host`
- Entity: `number.dogstatsd_port`

**Query in Datadog:**
```
iot.pressure{service:water,source:uno}
```

## Technical Specifications

**Arduino:**
- ADC: 10-bit (0-1023)
- Reference: 5.0V (Vcc)
- Sample rate: 1 Hz
- Averaging: 8 samples per channel
- UART: 115200 baud, 8N1, TX only

**ESP8266:**
- Platform: ESP-12E
- Framework: Arduino
- ESPHome: 2025.10.2
- RAM: 80KB (40.9% used)
- Flash: 4MB (40.6% used)
- UART: GPIO3 (RX only), 115200 baud
- Update intervals:
  - UART parse: 200ms
  - Datadog metrics: 15s

**CSV Format:**
```
Field 0: Timestamp (ms)
Field 1-4: Raw ADC values (0-1023)
Field 5-8: Calculated voltages (0.000-5.000V)
```

## Files

```
firmware/
├── arduino/
│   ├── uno_analog4_production.ino       # Main firmware
│   └── uno_analog4_scan_all_pins.ino   # Diagnostic tool
└── esphome/
    ├── esp8266_xbee_uno_bridge.yaml    # ESPHome config
    └── dogstatsd_util.h                 # DogStatsD library
```

## License

MIT License

## Support

For issues or questions, open a GitHub issue.

## Related Projects

See my other ESP/Arduino projects:
- [eletechsup-ES32D26](https://github.com/javazdd/eletechsup-ES32D26) - ESP32 environmental monitoring
- [esp32-environmental-plus](https://github.com/javazdd/esp32-environmental-plus) - Extended environmental sensors
- [starlink-metrics-collector](https://github.com/javazdd/starlink-metrics-collector) - Starlink monitoring

---

**Hardware Status:** ✅ Running 24/7 in production

**Last Updated:** November 23, 2025
