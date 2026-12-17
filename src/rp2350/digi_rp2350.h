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

// Lean APRS digipeater for the RP2350 port. Faithful port of the WIDEn-N path
// rewriting from src/digi_utils.cpp (DIGI_Utils), trimmed to the single-radio /
// same-frequency case (no cross-freq, no third-party, no message queries — those
// belong to the iGate/TNC paths). Read-only on Config; keeps its own small dedup
// ring buffer to break repeater loops.
//
// Modes (Config.digi.mode, matching the web UI since V4.0.0):
//   0  OFF
//   1  WIDE1 (fill-in) digi  — consume WIDE1-1 only
//   2  WIDE2 (+WIDE1) digi   — consume WIDE1-1 and WIDE2-n
//   3  own-callsign digi     — repeat only when our callsign is next in the path
// While the backup digi runs (Config.digi.backupDigiMode ticked AND APRS-IS down,
// see g_backupDigi in main.cpp) only WIDE1-1 is repeated, whatever the mode.
namespace Digi {
    // True when digipeating is enabled (so the caller can skip the work entirely).
    bool enabled();

    // Given the RAW received packet (WITH the 3-byte LoRa-APRS header), returns
    // the headerless packet to re-transmit over RF ("SENDER>PATH:payload"), or ""
    // if this packet should not be digipeated (off, self, dup, no WIDE to consume,
    // invalid callsign, NOGATE in the path).
    String process(const String& rawPacket);
}
