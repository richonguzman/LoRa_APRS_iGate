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

#include <APRSPacketLib.h>
#include <esp_sntp.h>
#include "configuration.h"
#include "network_manager.h"
#include "ntp_utils.h"
#include "time.h"


extern      Configuration  Config;
extern      NetworkManager *networkManager;
bool        ntpStarted  = false;
bool        ntpSynced   = false;


namespace NTP_Utils {

    static bool readClock(struct tm* info) {    // instant read: getLocalTime(&t, 0) fails at random if millis() ticks before its first check
        time_t now = time(nullptr);
        localtime_r(&now, info);
        return info->tm_year > (2016 - 1900);   // false until first NTP sync
    }

    bool setup() {
        if (networkManager->isConnected() && Config.digi.ecoMode == 0 && !APRSPacketLib::checkNocall(Config.callsign)) {
            long gmt = Config.ntp.gmtCorrection * 3600;
            Serial.println("[NTP] Setting up, TZ offset: " + String(gmt) + " Server: " +  Config.ntp.server);
            sntp_set_sync_interval(3 * 60 * 60 * 1000);         // Update interval 3 hours (ESP32 internal clock drift is negligible in that time)
            configTime(gmt, 0, Config.ntp.server.c_str());      // SNTP runs in background (DNS + retries) and never blocks the loop
            ntpStarted = true;
            return true;
        }
        return false;
    }

    void update() {
        if (!networkManager->isConnected() || Config.digi.ecoMode != 0 || APRSPacketLib::checkNocall(Config.callsign)) {
            return;
        }
        if (!ntpStarted) {
            if (!setup()) {
                return;
            }
        }
        if (!ntpSynced) {
            struct tm timeinfo;
            if (readClock(&timeinfo)) {
                ntpSynced = true;
                Serial.println("[NTP] Time synced: " + getFormatedTime());
            }
        }
    }

    String getFormatedTime() {
        if (Config.digi.ecoMode != 0) return "DigiEcoMode Active";
        struct tm timeinfo;
        if (!ntpStarted || !readClock(&timeinfo)) return "";
        char formatedTime[9];
        strftime(formatedTime, sizeof(formatedTime), "%H:%M:%S", &timeinfo);
        return String(formatedTime);
    }

    String getFormatedDate() {
        if (Config.digi.ecoMode != 0) return "";
        struct tm timeinfo;
        if (!ntpStarted || !readClock(&timeinfo)) return "";
        char formatedDate[11];
        strftime(formatedDate, sizeof(formatedDate), "%Y-%m-%d", &timeinfo);
        return String(formatedDate);
    }

}
