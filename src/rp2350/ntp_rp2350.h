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

// Lean SNTP client over the W5500 (EthernetUDP) — replaces the ESP32 ntp_utils
// (NTPClient + WiFiUDP). Non-blocking: poll() fires a request and picks up the
// reply on a later call. Time is local (Config.ntp.gmtCorrection applied). Used
// for real timestamps in the web views / heartbeat. netTask only (W5500 owner).
namespace Ntp {
    void     poll();                 // sync periodically (~15 min); call each net loop
    bool     synced();               // true once a reply has been received
    uint32_t nowEpoch();             // current LOCAL unix epoch, 0 if not synced
    String   hms(uint32_t epoch);    // "HH:MM:SS" from a local epoch
    String   ymd(uint32_t epoch);    // "YYYY-MM-DD" from a local epoch
}
