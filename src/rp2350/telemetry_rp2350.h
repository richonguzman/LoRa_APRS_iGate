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

// APRS structured telemetry for the RP2350 iGate, classic "T#" data packets
// (universally parsed by aprs.fi; the Base91 "|...|"-in-comment form did not
// register there). Operational channels (no battery — this board has none):
//   A1 RxPkts  RF packets since last report   A2 Heard  stations heard
//   A3 RSSI    last RX dBm                     A4 SNR    last RX dB   (A5 spare)
// Sent as its own packet alongside the APRS-IS beacon; EQNS./UNIT./PARM. define
// the channels (sent to self at boot + ~daily). netTask only.
namespace Telemetry {
    String dataPacket();        // "CALL>APLRG1,TCPIP,qAC:T#nnn,a1..a5,bits"; advances seq
    bool   dueDefinitions();    // true at boot and every ~24 h
    void   sendDefinitions();   // AprsIs::send the EQNS./UNIT./PARM. messages
}
