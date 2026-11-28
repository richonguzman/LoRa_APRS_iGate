/* Copyright (C) 2026 Ricardo Guzman - CA2RXU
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
#include <TinyGPS++.h>
#include "telemetry_utils.h"
#include "configuration.h"
#include "network_manager.h"
#include "station_utils.h"
#include "battery_utils.h"
#include "aprs_is_utils.h"
#include "board_pinout.h"
#include "power_utils.h"
#include "syslog_utils.h"
#include "thermal_utils.h"
#include "A7670_utils.h"
#include "lora_utils.h"
#include "wifi_utils.h"
#include "gps_utils.h"
#include "wx_utils.h"
#include "display.h"
#include "utils.h"

#define DAY_MS (24UL * 60UL * 60UL * 1000UL)

extern Configuration        Config;
extern NetworkManager       *networkManager;
extern TinyGPSPlus          gps;
extern String               versionDate;
extern String               firstLine;
extern String               secondLine;
extern String               thirdLine;
extern String               fourthLine;
extern String               fifthLine;
extern String               sixthLine;
extern String               seventhLine;
extern String               iGateAPRSISBeaconPacket;
extern String               iGateLoRaBeaconPacket;
extern int                  rssi;
extern float                snr;
extern int                  freqError;
extern String               distance;
extern int                  wxModuleType;
extern bool                 backupDigiMode;
extern bool                 shouldSleepLowVoltage;
extern bool                 transmitFlag;
extern bool                 passcodeValid;
extern bool                 sendEUP;    // Equations Units Parameters

extern std::vector<LastHeardStation>    lastHeardStations;

bool        statusUpdate            = true;
bool        beaconUpdate            = false;
uint32_t    lastBeaconTx            = 0;
uint32_t    lastScreenOn            = millis();
uint32_t    lastStatusTx            = 0;
bool        stationCallsignIsValid  = false;
uint32_t    rfBeaconCounter         = 0;


namespace Utils {

    void processStatus() {
        bool sendOverAPRSIS = Config.beacon.sendViaAPRSIS && Config.aprs_is.active && networkManager->isConnected();
        bool sendOverRF     = !Config.beacon.sendViaAPRSIS && Config.beacon.sendViaRF;

        if (!sendOverAPRSIS && !sendOverRF) {
            statusUpdate = false;
            return;
        }

        String statusCallsign   = (Config.tacticalCallsign == "") ? Config.callsign : Config.tacticalCallsign;
        String statusPacket     = APRSPacketLib::generateStatusPacket(statusCallsign, "APLRG1", Config.beacon.path, Config.beacon.statusPacket);

        if (sendOverAPRSIS) {
            String aprsisStatusPacket = APRSPacketLib::generateAPRSISPacket(statusPacket);
            APRS_IS_Utils::upload(aprsisStatusPacket);
            SYSLOG_Utils::logAPRSISTx(aprsisStatusPacket);
        } else {
            STATION_Utils::addToOutputPacketBuffer(statusPacket, true); // treated also as beacon on Tx Freq
        }
        statusUpdate = false;
        lastStatusTx = millis();
    }

    void checkStatusInterval() {
        if (lastStatusTx == 0 || millis() - lastStatusTx > DAY_MS) statusUpdate = true;
    }

    String getLocalIP() {
        if (Config.digi.ecoMode == 1 || Config.digi.ecoMode == 2) {
            return "** WiFi AP  Killed **";
        } else if (networkManager->isEthernetConnected()) {
            return "LAN: " + networkManager->getEthernetIP().toString();
        } else if (!networkManager->isWiFiConnected() && networkManager->isWifiAPActive()) {
            return "IP :  " + networkManager->getWiFiAPIP().toString();
        } else if (backupDigiMode) {
            return "- BACKUP DIGI MODE -";
        } else {
            return "IP :  " + networkManager->getWiFiIP().toString();
        }
    }

    void setupDisplay() {
        if (Config.digi.ecoMode != 1) displaySetup();
        #ifdef INTERNAL_LED_PIN
            digitalWrite(INTERNAL_LED_PIN,HIGH);
        #endif
        Serial.println("\nStarting Station: " + Config.callsign + "   Version: " + versionDate);
        Serial.print("(DigiEcoMode: ");
        if (Config.digi.ecoMode == 0) {
            Serial.println("OFF)");
        } else if (Config.digi.ecoMode == 1) {
            Serial.println("ON)");
        } else {
            Serial.println("ON / Only Serial Output)");
        }
        displayShow(" LoRa APRS", "", "", "   ( iGATE & DIGI )", "", "" , "  CA2RXU  " + versionDate, 4000);
        #ifdef INTERNAL_LED_PIN
            digitalWrite(INTERNAL_LED_PIN,LOW);
        #endif
        if (Config.tacticalCallsign != "") {
            firstLine = Config.tacticalCallsign;
        } else {
            firstLine = Config.callsign;
        }
        seventhLine = "     listening...";
    }

    void showActiveStations() {
        char buffer[30]; // Adjust size as needed
        sprintf(buffer, "Stations (%dmin) = %2d", Config.rememberStationTime, lastHeardStations.size());
        fourthLine = buffer;
    }

    void checkBeaconInterval() {
        uint32_t lastTx = millis() - lastBeaconTx;
        if (lastBeaconTx == 0 || lastTx >= Config.beacon.interval * 60 * 1000) {
            beaconUpdate = true;
        }

        bool configLocationIsValid = !(Config.beacon.latitude == 0.0 && Config.beacon.longitude == 0.0);
        #ifdef HAS_GPS
            if (Config.beacon.gpsActive) {      // GPS activated
                if (!gps.location.isValid()) {
                    GPS_Utils::getData();       // refresh GPS
                    beaconUpdate = false;
                }
            } else {                            // GPS not active: use saved data in Config
                if (!configLocationIsValid) beaconUpdate = false;
            }
        #else                                   // No GPS available: use saved data in Config
            if (!configLocationIsValid) beaconUpdate = false;
        #endif

        if (beaconUpdate) {
            #ifdef SOLAR_CHARGE_PIN
                POWER_Utils::checkSolarCharge();    // solar boards: enable/disable charging by board temperature
            #endif
            if (!Config.display.alwaysOn && Config.display.timeout != 0) displayToggle(true);

            TELEMETRY_Utils::checkEUPInterval();
            if (sendEUP &&
                Config.battery.sendVoltageAsTelemetry &&
                !Config.wxsensor.active &&
                (Config.battery.sendInternalVoltage || Config.battery.sendExternalVoltage) &&
                (lastBeaconTx > 0)) {
                TELEMETRY_Utils::sendEquationsUnitsParameters();
            }

            STATION_Utils::deleteNotHeard();

            showActiveStations();

            String aprsisBeaconPacket   = iGateAPRSISBeaconPacket;
            String loraBeaconPacket     = iGateLoRaBeaconPacket;
            #ifdef HAS_GPS
                if (Config.beacon.gpsActive && Config.digi.ecoMode == 0) {
                    GPS_Utils::getData();
                    if (gps.location.isUpdated() && gps.location.lat() != 0.0 && gps.location.lng() != 0.0) {
                        String beaconCallsign   = (stationCallsignIsValid && Config.tacticalCallsign != "") ? Config.tacticalCallsign : Config.callsign;
                        String encodedGPS       = APRSPacketLib::encodeGPSIntoBase91(gps.location.lat(),gps.location.lng(), 0, 0, Config.beacon.symbol, false, 0, true, Config.beacon.ambiguityLevel);

                        loraBeaconPacket    = APRSPacketLib::generateBase91GPSBeaconPacket(beaconCallsign, "APLRG1", Config.beacon.path, Config.beacon.overlay, encodedGPS);
                        aprsisBeaconPacket  = APRSPacketLib::generateAPRSISPacket(loraBeaconPacket);
                    }
                }
            #endif

            if (Config.wxsensor.active) {
                String sensorData = (wxModuleType == 0) ? ".../...g...t..." : WX_Utils::readDataSensor();
                aprsisBeaconPacket  += sensorData;
                loraBeaconPacket    += sensorData;
            }
            aprsisBeaconPacket      += Config.beacon.comment;                           // APRS-IS beacon always carries the comment
            int commentEveryX       = max(1, Config.beacon.rfCommentEveryXBeacons);   // safety: 0 or negative behaves as "every beacon"
            if (rfBeaconCounter % commentEveryX == 0) loraBeaconPacket += Config.beacon.comment;
            if (stationCallsignIsValid && Config.tacticalCallsign != "") {
                aprsisBeaconPacket  += " de ";
                aprsisBeaconPacket  += Config.callsign;
                loraBeaconPacket    += " de ";
                loraBeaconPacket    += Config.callsign;
            }

            #if defined(BATTERY_PIN) || defined(HAS_AXP192) || defined(HAS_AXP2101)
                if (Config.battery.sendInternalVoltage || Config.battery.monitorInternalVoltage) {
                    float internalVoltage       = BATTERY_Utils::checkInternalVoltage();
                    if (Config.battery.monitorInternalVoltage && internalVoltage < Config.battery.internalSleepVoltage) {
                        aprsisBeaconPacket      += " **IntBattWarning:SLEEP**";
                        loraBeaconPacket        += " **IntBattWarning:SLEEP**";
                        shouldSleepLowVoltage   = true;
                    }

                    if (Config.battery.sendInternalVoltage) {
                        char internalVoltageInfo[10];   // Enough to hold "xx.xxV\0"
                        snprintf(internalVoltageInfo, sizeof(internalVoltageInfo), "%.2fV", internalVoltage);

                        char sixthLineBuffer[25];       // Enough to hold "    (Batt=xx.xxV)"
                        snprintf(sixthLineBuffer, sizeof(sixthLineBuffer), "    (Batt=%s)", internalVoltageInfo);
                        sixthLine = sixthLineBuffer;

                        if (!Config.battery.sendVoltageAsTelemetry) {
                            aprsisBeaconPacket  += " Batt=";
                            aprsisBeaconPacket  += internalVoltageInfo;
                            loraBeaconPacket    += " Batt=";
                            loraBeaconPacket    += internalVoltageInfo;
                        }
                    }
                }
            #endif

            #ifndef HELTEC_WP_V1
                if (Config.battery.sendExternalVoltage || Config.battery.monitorExternalVoltage) {
                    float externalVoltage       = BATTERY_Utils::checkExternalVoltage();
                    if (Config.battery.monitorExternalVoltage && externalVoltage < Config.battery.externalSleepVoltage) {
                        aprsisBeaconPacket      += " **ExtBattWarning:SLEEP**";
                        loraBeaconPacket        += " **ExtBattWarning:SLEEP**";
                        shouldSleepLowVoltage   = true;
                    }

                    if (Config.battery.sendExternalVoltage) {
                        char externalVoltageInfo[10];  // "xx.xxV\0" (max 7 chars)
                        snprintf(externalVoltageInfo, sizeof(externalVoltageInfo), "%.2fV", externalVoltage);

                        char sixthLineBuffer[25];  // Ensure enough space
                        snprintf(sixthLineBuffer, sizeof(sixthLineBuffer), "    (Ext V=%s)", externalVoltageInfo);
                        sixthLine = sixthLineBuffer;

                        if (!Config.battery.sendVoltageAsTelemetry) {
                            aprsisBeaconPacket  += " Ext=";
                            aprsisBeaconPacket  += externalVoltageInfo;
                            loraBeaconPacket    += " Ext=";
                            loraBeaconPacket    += externalVoltageInfo;
                        }
                    }
                }
            #endif

            if (Config.battery.sendVoltageAsTelemetry && !Config.wxsensor.active && (Config.battery.sendInternalVoltage || Config.battery.sendExternalVoltage)){
                String encodedTelemetry = TELEMETRY_Utils::generateEncodedTelemetry();
                aprsisBeaconPacket  += encodedTelemetry;
                loraBeaconPacket    += encodedTelemetry;
            }

            if (Config.beacon.sendViaAPRSIS && Config.aprs_is.active && passcodeValid && !backupDigiMode) {
                Utils::println("-- Sending Beacon to APRSIS --");
                displayShow(firstLine, secondLine, thirdLine, fourthLine, fifthLine, sixthLine, "SENDING IGATE BEACON", 0);
                seventhLine = "     listening...";
                #ifdef HAS_A7670
                    A7670_Utils::uploadToAPRSIS(aprsisBeaconPacket);
                #else
                    APRS_IS_Utils::upload(aprsisBeaconPacket);
                #endif
                if (Config.syslog.logBeaconOverTCPIP) SYSLOG_Utils::logAPRSISTx(aprsisBeaconPacket);
            }

            if (Config.beacon.sendViaRF || backupDigiMode) {
                Utils::println("-- Sending Beacon to RF --");
                displayShow(firstLine, secondLine, thirdLine, fourthLine, fifthLine, sixthLine, "SENDING DIGI BEACON", 0);
                seventhLine = "     listening...";
                STATION_Utils::addToOutputPacketBuffer(loraBeaconPacket, true);
                rfBeaconCounter++;
            }

            lastBeaconTx = millis();
            lastScreenOn = millis();
            beaconUpdate = false;
        }

        checkStatusInterval();
        if (statusUpdate && Config.beacon.statusActive && !Config.beacon.statusPacket.isEmpty()) processStatus();
    }

    void checkDisplayInterval() {
        #ifdef DISPLAY_WAKE_BUTTON_PIN     // button press turns the display back on and restarts the timeout
            static bool wakeButtonInit = false;
            if (!wakeButtonInit) {
                pinMode(DISPLAY_WAKE_BUTTON_PIN, INPUT_PULLUP);
                wakeButtonInit = true;
            }
            if (digitalRead(DISPLAY_WAKE_BUTTON_PIN) == LOW) {
                displayToggle(true);
                lastScreenOn = millis();
            }
        #endif
        uint32_t lastDisplayTime = millis() - lastScreenOn;
        if (!Config.display.alwaysOn && lastDisplayTime >= Config.display.timeout * 1000) {
            displayToggle(false);
        }
    }

    void validateFreqs() {
        if (Config.loramodule.txFreq != Config.loramodule.rxFreq && abs(Config.loramodule.txFreq - Config.loramodule.rxFreq) < 125000) {
            Serial.println("Tx Freq less than 125kHz from Rx Freq ---> NOT VALID");
            displayShow("Tx Freq is less than ", "125kHz from Rx Freq", "device will autofix", "and then reboot", 1000);
            Config.loramodule.txFreq = Config.loramodule.rxFreq; // Inform about that but then change the TX QRG to RX QRG and reset the device
            Config.beacon.beaconFreq = 1;   // return to LoRa Tx Beacon Freq
            Config.writeFile();
            ESP.restart();
        }
    }

    String padForDisplay(const String& text) {      // left-aligned, 9 chars wide (callsign column on screen)
        char buffer[10];
        snprintf(buffer, sizeof(buffer), "%-9s", text.c_str());
        return String(buffer);
    }

    void updateLoRaPacketDisplayInfo(APRSPacket& aprsPacket, const uint8_t packetType) {
        switch (packetType) {
            case 0: // LoRa-APRS
                fifthLine = "LoRa Rx ----> APRS-IS";
                break;
            case 1: // Digipeater
                fifthLine = "LoRa Rx ----> LoRa Tx";
                break;
        }

        sixthLine = padForDisplay(aprsPacket.sender);

        switch (aprsPacket.type) {
            case 1:     // MESSAGE
                sixthLine += "> MESSAGE";
                break;
            case 2:     // STATUS
                sixthLine += "> NEW STATUS";
                break;
            case 0:     // GPS
                sixthLine += "> GPS BEACON";
                if (!Config.syslog.active) GPS_Utils::buildDistanceAndComment(aprsPacket.latitude, aprsPacket.longitude, aprsPacket.payload);
                seventhLine = "RSSI:";
                seventhLine += String(rssi);
                seventhLine += "dBm";
                seventhLine += (rssi <= -100) ? " " : "  ";
                if (distance.indexOf(".") == 1) seventhLine += " ";
                seventhLine += "D:";
                seventhLine += distance;
                seventhLine += "km";
                break;
            case 3:     // TELEMETRY
                sixthLine += "> TELEMETRY";
                break;
            case 4:     // MIC-E
                sixthLine += ">  MIC-E";
                break;
            case 5:     // OBJECT
                sixthLine += ">  OBJECT";
                break;
            default:    // unrecognized
                sixthLine += "> ?????????";
                break;
        }
        if (aprsPacket.type != 0) {    // Common assignment for non-GPS cases
            seventhLine = "RSSI:";
            seventhLine += String(rssi);
            seventhLine += "dBm SNR: ";
            seventhLine += String(snr);
            seventhLine += "dBm";
        }
    }

    void updateAPRSISPacketDisplayInfo(const String& packet) {
        fifthLine = "APRS-IS ----> LoRa Tx";

        sixthLine = padForDisplay(packet.substring(0,packet.indexOf(">")));

        if (packet.indexOf("::") > 0) {
            sixthLine += "> MESSAGE";
        } else {
            sixthLine += ">  OBJECT";
        }
        seventhLine = "";
    }

    void print(const String& text) {
        if (!Config.tnc.enableSerial) {
            Serial.print(text);
        }
    }

    void println(const String& text) {
        if (!Config.tnc.enableSerial) {
            Serial.println(text);
        }
    }

    void checkRebootMode() {
        if (Config.rebootMode && Config.rebootModeTime > 0) {
            Serial.println("(Reboot Time Set to " + String(Config.rebootModeTime) + " hours)");
        }
    }

    void checkRebootTime() {
        if (Config.rebootMode && Config.rebootModeTime > 0) {
            if (millis() > Config.rebootModeTime * 60 * 60 * 1000) {
                Serial.println("\n*** Automatic Reboot Time Restart! ****\n");
                ESP.restart();
            }
        }
    }

    void checkSleepByLowBatteryVoltage(uint8_t mode) {
        if (shouldSleepLowVoltage) {
            if (mode == 0) {    // at startup
                delay(3000);
            }
            Serial.println("\n\n*** Sleeping Low Battery Voltage ***\n\n");
            esp_sleep_enable_timer_wakeup(30 * 60 * 1000000); // sleep 30 min
            if (mode == 1) {    // low voltage detected after a while
                displayToggle(false);
            }
            #ifdef VEXT_CTRL_PIN
                POWER_Utils::vext_ctrl_OFF();       // VEXT off before deep sleep (always, regardless of ecoMode)
            #endif
            #ifdef FAN_CTRL_PIN
                THERMAL_Utils::turnOffFan();
            #endif
            LoRa_Utils::sleepRadio();
            POWER_Utils::deactivateGPS();       // GPS rail off (AXP boards), otherwise it keeps draining the low battery while sleeping
            #ifdef RADIO_VCC_PIN
                digitalWrite(RADIO_VCC_PIN, LOW);   // cut LoRa module power (QRP Labs LightGateway) so it draws nothing while sleeping
            #endif
            #ifdef SOLAR_CHARGE_PIN
                gpio_hold_en((gpio_num_t)SOLAR_CHARGE_PIN);     // keep charge on/off decided by temperature while sleeping
                gpio_deep_sleep_hold_en();
            #endif
            transmitFlag = true;
            delay(100);
            esp_deep_sleep_start();
        }
    }

    bool callsignIsValid(const String& callsign) {
        if (callsign == "WLNK-1") return true;
        int totalCallsignLength = callsign.length();
        if (totalCallsignLength < 4) return false;

        int hyphenIndex         = callsign.indexOf("-");
        int baseCallsignLength  = (hyphenIndex > 0) ? hyphenIndex : totalCallsignLength;

        if (hyphenIndex > 0) {    // SSID Validation
            if (hyphenIndex < 4) return false;                                  // base Callsign must have at least 4 characters
            int ssidStart   = hyphenIndex + 1;
            int ssidLength  = totalCallsignLength - ssidStart;
            if (ssidLength == 0 || ssidLength > 2) return false;
            if (callsign.indexOf('-', ssidStart) != -1) return false;           // avoid another "-" in ssid
            if (ssidLength == 2 && callsign[ssidStart] == '0') return false;    // ssid can't start with "0"
            for (int i = ssidStart; i < totalCallsignLength; i++) {
                if (!isDigit(callsign[i])) return false;
            }
        }

        if (baseCallsignLength < 4 || baseCallsignLength > 6) return false;

        bool padded = false;    // Callsigns with 4 characters like A0AA are padded into 5 characters for further analisis : A0AA --> _A0AA
        if (baseCallsignLength == 4 && isAlpha(callsign[0]) && isDigit(callsign[1]) && isAlpha(callsign[2]) && isAlpha(callsign[3])) padded = true;
        char c0, c1, c2, c3;
        if (padded) {
            c0 = ' ';
            c1 = callsign[0];
            c2 = callsign[1];
            c3 = callsign[2];
        } else {
            c0 = callsign[0];
            c1 = callsign[1];
            c2 = callsign[2];
            c3 = callsign[3];
        }
        if (!isDigit(c2) || !isAlpha(c3)) {                                     // __0A__ must be validated
            if (c0 != 'R' && !isDigit(c1) && !isAlpha(c2)) return false;        // to accepto R0A___
        }

        bool isValid =
            ((isAlphaNumeric(c0) || c0 == ' ') && isAlpha(c1)) ||               //  AA0A (+A+A) + _A0AA (+A) + 0A0A (+A+A)
            (isAlpha(c0) && isDigit(c1)) ||                                     //  A00A (+A+A)
            (c0 == 'R' && baseCallsignLength == 6 && isDigit(c1) && isAlpha(c2) && isAlpha(c3) && isAlpha(callsign[4]));  //  R0AA (+A+A)
        if (!isValid) return false;                                             // also 00__ avoided

        if (baseCallsignLength > 4 ) {                                          // to validate ____AA
            for (int i = 4; i < baseCallsignLength; i++) {
                if (!isAlpha(callsign[i])) return false;
            }
        }
        return true;
    }

    void startupDelay() {
        if (Config.startupDelay > 0) {
            displayShow("", "  STARTUP DELAY ...", "", "", 0);
            delay(Config.startupDelay * 60 * 1000);
        }
    }

}
