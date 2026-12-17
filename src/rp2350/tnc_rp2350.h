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

// KISS TNC server for the RP2350 iGate (TCP :8001 over the W5500). Lets external
// APRS clients (APRSdroid, Xastir, YAAC, ...) use the iGate's LoRa radio:
//   client -> KISS frame -> decode -> RF TX (and optional APRS-IS bridge)
//   RF RX  -> KISS-encode -> all connected clients
// Reuses the validated KISS codec (src/kiss_utils.cpp). All calls run from
// netTask (the W5500 owner); RF TX is handed to loraTask via enqueueRfFrame().
namespace Tnc {
    void setup();                          // start the server if Config.tnc.enableServer
    void poll();                           // accept clients + read their KISS frames
    void broadcast(const String& tnc2frame); // a received RF frame -> KISS clients
}
