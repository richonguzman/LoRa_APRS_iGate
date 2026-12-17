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

// MQTT bridge for the RP2350 iGate (PubSubClient over EthernetClient; replaces
// the ESP32 mqtt_utils' WiFiClient). When Config.mqtt.active:
//   - publishes each received RF packet to "<topic>/<sender>"
//   - subscribes to "<topic>/<callsign>/#"; payloads are transmitted over RF
//   - optionally publishes our own beacon to "<topic>/<callsign>" (beaconOverMqtt)
// netTask only (W5500 owner); RF downlink goes through enqueueRfFrame().
namespace Mqtt {
    void setup();                          // configure broker + callback if active
    void loop();                           // (re)connect + pubSub.loop(); call each net loop
    void publishRx(const String &frame);   // a received RF frame -> MQTT
    void publishBeacon(const String &line); // own beacon -> MQTT (if beaconOverMqtt)
}
