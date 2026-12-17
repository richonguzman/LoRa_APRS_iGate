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

#ifndef UTILS_H_
#define UTILS_H_

#include <APRSPacketLib.h>
#include <Arduino.h>

#define RECEIVED_PACKETS_MAX    20      // Received Packets list in the WebUI (RP2350: RXPKT_MAX in rp2350/eth_web.cpp)

class ReceivedPacket {
public:
    String  rxDate;
    String  rxTime;
    String  packet;
    int     RSSI;
    float   SNR;
};

namespace Utils {

    void    processStatus();
    String  getLocalIP();
    void    setupDisplay();
    void    showActiveStations();
    void    checkBeaconInterval();
    void    checkDisplayInterval();
    void    validateFreqs();
    String  padForDisplay(const String& text);
    void    updateLoRaPacketDisplayInfo(APRSPacket& aprsPacket, const uint8_t packetType);
    void    updateAPRSISPacketDisplayInfo(const String& packet);
    void    print(const String& text);
    void    println(const String& text);
    void    checkRebootMode();
    void    checkRebootTime();
    void    checkSleepByLowBatteryVoltage(uint8_t mode);
    bool    callsignIsValid(const String& callsign);
    void    startupDelay();

}

#endif