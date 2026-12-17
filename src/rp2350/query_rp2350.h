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

// Lean port of QUERY_Utils (src/query_utils.cpp) for the RP2350 iGate. Answers
// APRS message queries directed at our callsign, received over RF. Supported
// public queries: ?APRS?/H/HELP/? (help), ?APRSV (version), ?APRSP (position),
// ?APRSL (last-heard list), ?APRSSR (signal report of the last RX). Manager-only
// remote control (?EM=/?TX=/?COMMIT) is NOT ported (EcoMode/txActive gating not
// in the RP2350 feature set).
//
// Replies and acks are enqueued into the Station RF output buffer (anti-collision).
// Call from loraTask only.
namespace Query {
    // If `body` (headerless "SENDER>PATH::ADDRESSEE :text") is an APRS message
    // addressed to our callsign: send an ack (when it carries a {msgid}) and, if
    // the text is a query, enqueue the reply over RF. Returns true when it was a
    // query for us (caller should NOT gate/digipeat it). A non-query message for
    // us is acked but returns false (let the caller gate it as usual).
    bool handleMessage(const String& body, const String& sender);
}
