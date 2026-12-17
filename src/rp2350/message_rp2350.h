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

// Originate APRS text messages from the iGate. A small feature (no UI yet — first
// driven over the web /action API for testing the query responder, later wirable
// to the SPA). Builds a standard APRS message packet:
//   CALL>APLRG1[,path]::ADDRESSEE :text        (addressee padded to 9 chars)
// The text is sent verbatim; append a "{id" suffix if you want the recipient to
// ack it.
namespace Message {
    // Pure builders (read-only on Config) — safe to call from any task. Return ""
    // on empty to/text.
    //   buildRF    : headerless packet for Station::enqueueTx (RF; LoRa_Utils
    //                prepends the 3-byte LoRa-APRS header at TX).
    //   buildAprsis: line for AprsIs::send (APRS-IS over TCP, TCPIP* q-construct).
    String buildRF(const String& to, const String& text);
    String buildAprsis(const String& to, const String& text);
}
