# Sightline bridge (ESP32-S3)

Makes the rail wireless. One ESP32-S3 sits between the radio and the GRBL Arduino.

| Link | From | What works |
|---|---|---|
| Bluetooth | Sightline web app in Chrome on a Mac — **Connect Bluetooth** | Everything (face tracking, click-to-aim, zoom) |
| Wi-Fi | Any phone: join Wi-Fi `SIGHTLINE` (password `sightline`), open `http://192.168.4.1` | Rail / pan / tilt jog, stop, zero |
| USB | Arduino's own USB-B port | Everything, plus re-flashing GRBL |

When nobody is connected by radio the ESP lets go of the serial line, so USB behaves as if the ESP was not there.

## Flash

Arduino IDE → Boards Manager → install **esp32 by Espressif** (3.x) → board **ESP32S3 Dev Module** → open `sightline_bridge/sightline_bridge.ino` → Upload (use the ESP's USB-C port marked COM/UART; if upload does not start, hold BOOT, tap RST, release BOOT).

## Wiring

| ESP32-S3 | Arduino / CNC shield | Note |
|---|---|---|
| GPIO17 (TX) | RX (D0) | direct (the ESP lets go of this wire when no radio client is connected) |
| GPIO18 (RX) | TX (D1) | through a divider: 10k from TX, then 20k (two 10k in series) to GND; ESP pin on the middle |
| GND | GND | |
| 5V (5Vin) | buck converter 5V | |

Arduino 5V pin ← buck converter 5V through a diode (stripe toward the Arduino), so USB and the buck never fight.

![wiring](wiring_esp32_v1.png)

Status: written but **not yet compiled or run on hardware**. The app's Bluetooth path was tested against a fake Bluetooth device wired to the built-in simulator.
