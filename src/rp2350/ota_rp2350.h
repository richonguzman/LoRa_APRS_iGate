/* Copyright (C) 2026 Ricardo Guzman - CE2RXU
 *
 * This file is part of LoRa APRS iGate.
 *
 * LoRa APRS iGate is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * LoRa APRS iGate is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with LoRa APRS iGate. If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once
#include <Arduino.h>
#include <Ethernet.h>

// Network firmware update for the RP2350 iGate. Replaces the ESP32 ota_utils
// (ElegantOTA + ESPAsyncWebServer) with the arduino-pico Updater: the raw
// firmware.bin is streamed into flash and staged for the bootloader, which
// applies it on the next reboot. Served at POST /update over the W5500
// (netTask). HTTP Basic auth against Config.ota.username/password (when set).
//
//   curl -u user:pass --data-binary @firmware.bin http://<ip>/update
namespace Ota {
    void handleUpdate(EthernetClient &c, const String &authHeader, long contentLength);
}
