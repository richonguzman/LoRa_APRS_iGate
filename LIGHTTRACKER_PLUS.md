# QRP Labs LightTracker Plus 1.0 support

This adds what is needed to run the CA2RXU LoRa APRS iGate firmware on the **LightTracker Plus 1.0** (ESP32-S3, EBYTE E22-400M30S).

## Changes

| File | Change |
|---|---|
| `variants/QRPLabs_LightTracker_Plus_1_0/` | New board definition. A copy of LightGateway Plus 1.0 with GPS and the button added. |
| `src/power_utils.cpp` | If `GPS_VCC_PIN` is defined, the GPS power rail is switched in `activateGPS()` / `deactivateGPS()`. |
| `src/utils.cpp` | If `DISPLAY_WAKE_BUTTON_PIN` is defined, pressing the button turns the display back on and restarts the display timeout. |

Other boards are not affected; the new code is only enabled by `#define`s in this board definition.

## Pinout

| Function | Pin | Note |
|---|---|---|
| LoRa CS / RST / DIO1 / BUSY | 10 / 9 / 5 / 6 | SX1268 |
| LoRa SCK / MISO / MOSI | 12 / 13 / 11 | |
| LoRa RXEN / TXEN / VCC | 42 / 14 / 21 | |
| GPS RX (ESP32 RX ← GPS TX) | 18 | `GPS_TX` |
| GPS TX (ESP32 TX → GPS RX) | 17 | `GPS_RX` |
| GPS power | 33 | PNP: `LOW` = on |
| OLED SDA / SCL | 3 / 4 | SSD1306 |
| Button (BOOT) | 0 | Wakes the display |
| LED / Battery sense | 16 / 1 | |

GPS and pin values are taken from [lightaprs/LightLoRaAPRS](https://github.com/lightaprs/LightLoRaAPRS) `variants/light_tracker_plus_v1/variant.h`.

## Build

With PlatformIO:

```
pio run -e QRPLabs_LightTracker_Plus_1_0
```

On Windows, if the project path is long (260-character path limit), library headers are not found. Put the project in a short path (e.g. `C:\Users\<name>\igb`) and build there.

## Flashing

For the first install, "QRP Labs LightGateway Plus 1.0" can be selected in the official web flasher; the partition table is the same. After that, writing only the application is enough and the settings (SPIFFS) are kept:

```
esptool --port COMx --chip esp32s3 write-flash 0x10000 .pio/build/QRPLabs_LightTracker_Plus_1_0/firmware.bin
```

In normal operation the device shows up on USB as `303A:1001`; esptool puts it into download mode by itself. If that fails, hold BOOT, press and release RESET, then release BOOT.

## Notes

- **TX power:** The 22 dBm in the web UI is the SX1268 chip output. The E22-400M30S amplifier raises it to about 30 dBm (1 W). Do not transmit without an antenna connected.
- **Display timeout** is in seconds.
- **Battery voltage:** The LightGateway Plus divider factor is used; on the LightTracker Plus it may read about 0.2 V high.
- **CAD:** On this board CAD may keep reporting the channel as busy; disable it in the LoRa settings if needed.
- **No Bluetooth:** The ESP32-S3 has no Classic Bluetooth. For a KISS TNC, use TCP port 8001 over Wi-Fi.
