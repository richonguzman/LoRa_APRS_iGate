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

// Remote syslog (RFC5424 over UDP) for the RP2350 iGate. Replaces the ESP32
// syslog_utils (WiFiUDP) with EthernetUDP. The server is resolved ONCE at setup
// (literal IP or a single DNS lookup) and cached, so logging never does per-call
// DNS — that blocking-per-LOG behaviour is what reboot-looped the W5500 boards.
// netTask only (W5500 owner); fire-and-forget UDP.
namespace Syslog {
    void setup();                                          // resolve server once + begin UDP
    void logRx(const String &frame, int rssi, float snr);  // a received RF packet
    void logTx(const String &info);                        // a TX / APRS-IS event line
}
