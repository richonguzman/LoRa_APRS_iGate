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

// Lean APRS-IS uplink for the RP2350 iGate core path (RX LoRa -> APRS-IS),
// over the W5500 (EthernetClient). The full feature set (queries, digi, TNC,
// station tracking) of the original aprs_is_utils.cpp is deferred. All calls
// touch the W5500/SPI0, so run them from the same task that owns Ethernet.
namespace AprsIs {
    bool connect();                       // TCP connect + APRS-IS login
    bool connected();
    void poll();                          // drain incoming server lines (keepalive); drops a silent connection
    bool silentFor(uint32_t ms);          // no line from the server for `ms` (feeds the backup digi)
    void send(const String &line);        // send a raw APRS-IS line (e.g. beacon)
    void forward(const String &loraPacket, int rssi, float snr); // RX LoRa packet -> APRS-IS (qAO: receive-only iGate); rssi/snr feed the IS2 meta line
}
