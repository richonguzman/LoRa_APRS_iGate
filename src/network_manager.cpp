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

#include <Arduino.h>

#include "network_manager.h"

 // Constructor
NetworkManager::NetworkManager() { }

// Destructor
NetworkManager::~NetworkManager() { }

// Private methods

int NetworkManager::_findWiFiNetworkIndex(const String& ssid) const {
    for (size_t i = 0; i < _wifiNetworks.size(); i++) {
        if (_wifiNetworks[i].ssid == ssid) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool NetworkManager::_connectWiFi(const WiFiNetwork& network) {
    if (network.ssid.isEmpty()) {
        return false;
    }

    _wifiSTAmode = true;

    if (!_hostName.isEmpty()) {
        WiFi.setHostname(_hostName.c_str());
    }

    WiFi.mode(_wifiAPmode ? WIFI_AP_STA : WIFI_STA);

    // Each network has its own IP settings: apply them (static or DHCP) before every attempt,
    // so a static IP from a previous network never stays on a DHCP one.
    _applyWiFiIP(network);

    Serial.println("[NM] Attempting to connect to WiFi: " + network.ssid);
    _lastWiFiDisconnectReason = 0;
    WiFi.begin(network.ssid.c_str(), network.psk.c_str());

    Serial.print("[NM] Connecting ");

    int attempts = 0;
    while (!isWiFiConnected() && attempts < 10) {
        if (_lastWiFiDisconnectReason == WIFI_REASON_AUTH_FAIL) break;
        delay(500);
        #ifdef INTERNAL_LED_PIN
            digitalWrite(INTERNAL_LED_PIN,HIGH);
        #endif
        Serial.print('.');
        delay(500);
        #ifdef INTERNAL_LED_PIN
            digitalWrite(INTERNAL_LED_PIN,LOW);
        #endif
        attempts++;
    }
    Serial.println();

    if (isWiFiConnected()) {
        Serial.println("[NM] WiFi connected (" + String(network.useStaticIP ? "static IP" : "DHCP") + ")"
                        + " IP: " + WiFi.localIP().toString()
                        + " GW: " + WiFi.gatewayIP().toString()
                        + " Mask: " + WiFi.subnetMask().toString()
                        + " DNS: " + WiFi.dnsIP(0).toString() + " / " + WiFi.dnsIP(1).toString());
        return true;
    }

    if (_isWiFiAuthFailure()) {
        Serial.println("[NM] Wrong WiFi password for SSID: " + network.ssid);
        if (_wifiAuthFailSSID.isEmpty()) _wifiAuthFailSSID = network.ssid;
    }
    Serial.println("[NM] Failed to connect to WiFi after " + String(attempts) + " attempts. SSID: " + network.ssid);
    return false;
}

bool NetworkManager::_applyWiFiIP(const WiFiNetwork& network) {
    if (network.useStaticIP) {
        if (WiFi.config(network.ip, network.gateway, network.subnet, network.dns1, network.dns2)) {
            Serial.println("[NM] WiFi static IP for " + network.ssid + ": " + network.ip.toString()
                            + " GW: " + network.gateway.toString()
                            + " Mask: " + network.subnet.toString()
                            + " DNS: " + network.dns1.toString() + " / " + network.dns2.toString());
            return true;
        }
        Serial.println("[NM] Could not set WiFi static IP for " + network.ssid + ", using DHCP");
    }

    // IP 0.0.0.0 = drop any static IP and go back to DHCP
    if (!WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0))) {
        Serial.println("[NM] Warning: could not set WiFi DHCP for " + network.ssid);
        return false;
    }
    return !network.useStaticIP;
}

bool NetworkManager::_isWiFiAuthFailure() const {
    uint8_t reason = _lastWiFiDisconnectReason;
    return reason == WIFI_REASON_AUTH_FAIL || reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || reason == WIFI_REASON_HANDSHAKE_TIMEOUT;
}

void NetworkManager::_processAPTimeout() {
    if (!_wifiAPmode || _apTimeout == 0) {
        return;
    }

    // If any station is connected, reset the timer
    if (WiFi.softAPgetStationNum() > 0) {
        _apStartup = millis();
        return;
    }

    if (millis() - _apStartup > _apTimeout) {
        Serial.println("[NM] AP timeout reached. Disabling AP mode.");
        disableAP();
    }
}

void NetworkManager::_onNetworkEvent(arduino_event_id_t event, arduino_event_info_t info) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            _lastWiFiDisconnectReason = info.wifi_sta_disconnected.reason;
            break;
        case ARDUINO_EVENT_ETH_START:
            Serial.println("[NM] ETH Started");
            if (!_hostName.isEmpty()) {
                Serial.println("[NM] ETH Setting Hostname: " + _hostName);
                ETH.setHostname(_hostName.c_str());
            }
        break;
        case ARDUINO_EVENT_ETH_CONNECTED:
            Serial.println("[NM] ETH Connected");
            break;
        case ARDUINO_EVENT_ETH_GOT_IP:
            Serial.println("[NM] ETH Got IP");
            _ethernetConnected = true;
            break;
        case ARDUINO_EVENT_ETH_DISCONNECTED:
            Serial.println("[NM] ETH Disconnected");
            _ethernetConnected = false;
            break;
        case ARDUINO_EVENT_ETH_STOP:
            Serial.println("[NM] ETH Stopped");
            _ethernetConnected = false;
            break;
        default:
            break;
    }
}

// Initialize
bool NetworkManager::setup() {
    Serial.println("[NM] Initializing Networking...");

    WiFi.onEvent(
        [this](arduino_event_id_t event, arduino_event_info_t info) {
            _onNetworkEvent(event, info);
        });

    return true;
}

void NetworkManager::loop() {
    if (_wifiAPmode) {
        _processAPTimeout();
    }
}

void NetworkManager::setHostName(const String& hostName) {
    _hostName = hostName;
}

String NetworkManager::getHostName() const {
    return _hostName;
}

// WiFi methods

bool NetworkManager::setupAP(String apName, String apPsk) {
    _wifiAPmode = true;

    Serial.println("[NM] Starting AP mode: " + apName);

    // Full WiFi reset sequence
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(200);

    // Set up AP mode with optimized settings
    WiFi.mode(WIFI_AP);

    bool apStarted = WiFi.softAP(apName.c_str(), apPsk.c_str());
    delay(1000); // Give AP time to fully initialize

    if (apStarted) {
        Serial.println("[NM] AP setup successful");
        _apStartup = millis();
    }
    else {
        Serial.println("[NM] AP setup failed");
        return false;
    }

    IPAddress apIP = getWiFiAPIP();
    Serial.println("[NM] AP IP assigned: " + apIP.toString());

    return true;
}

bool NetworkManager::disableAP() {
    WiFi.mode(_wifiSTAmode ? WIFI_STA : WIFI_OFF);
    _wifiAPmode = false;

    return true;
}

void NetworkManager::setAPTimeout(unsigned long timeout) {
    Serial.println("[NM] Setting AP timeout to " + String(timeout / 1000) + " sec");
    _apTimeout = timeout;
}

void NetworkManager::addWiFiNetwork(const String& ssid, const String& psk) {
    if (ssid.isEmpty()) {
        return;
    }

    int index = _findWiFiNetworkIndex(ssid);
    if (index >= 0) {
        Serial.println("[NM] Updating WiFi network: " + ssid);
        _wifiNetworks[static_cast<size_t>(index)].psk = psk;
        _wifiNetworks[static_cast<size_t>(index)].useStaticIP = false;    // back to DHCP unless setWiFiNetworkStaticIP() follows
        return;
    }

    Serial.println("[NM] Adding WiFi network: " + ssid);
    WiFiNetwork network;
    network.ssid = ssid;
    network.psk = psk;
    _wifiNetworks.push_back(network);
}

bool NetworkManager::setWiFiNetworkStaticIP(const String& ssid, const String& staticIP, const String& gateway, const String& subnet, const String& dns1, const String& dns2) {
    int index = _findWiFiNetworkIndex(ssid);
    if (index < 0) {
        return false;
    }
    WiFiNetwork& network = _wifiNetworks[static_cast<size_t>(index)];
    network.useStaticIP = false;

    IPAddress ip, gw, sn, d1, d2;
    if (!ip.fromString(staticIP) || !gw.fromString(gateway) || !sn.fromString(subnet) ||
        (!dns1.isEmpty() && !d1.fromString(dns1)) ||
        (!dns2.isEmpty() && !d2.fromString(dns2))) {
        Serial.println("[NM] Invalid static IP configuration for WiFi " + ssid + ", using DHCP");
        return false;
    }

    network.ip          = ip;
    network.gateway     = gw;
    network.subnet      = sn;
    network.dns1        = dns1.isEmpty() ? gw : d1;    // no DNS given: without one names (APRS-IS, NTP...) don't resolve, so use the gateway (most routers answer DNS)
    network.dns2        = d2;
    network.useStaticIP = true;
    return true;
}

void NetworkManager::clearWiFiNetworks() {
    _wifiNetworks.clear();
}

bool NetworkManager::hasWiFiNetworks() const {
    return !_wifiNetworks.empty();
}

size_t NetworkManager::getWiFiNetworkCount() const {
    return _wifiNetworks.size();
}

bool NetworkManager::connectWiFi() {
    if (_wifiNetworks.empty()) {
        return false;
    }
    _wifiAuthFailSSID = "";

    for (size_t i = 0; i < _wifiNetworks.size(); i++) {
        disconnectWiFi();
        if (_connectWiFi(_wifiNetworks[i])) {
            return true;
        }
    }

    return false;
}

bool NetworkManager::connectWiFi(const String& ssid, const String& psk) {
    addWiFiNetwork(ssid, psk);
    return connectWiFi();
}

bool NetworkManager::disconnectWiFi() {
    WiFi.disconnect(true);
    WiFi.mode(_wifiAPmode ? WIFI_AP : WIFI_OFF);

    _wifiSTAmode = false;
    return true;
}

String NetworkManager::getWiFiSSID() const {
    return WiFi.SSID();
}

String NetworkManager::getWiFiAPSSID() const {
    return WiFi.softAPSSID();
}

String NetworkManager::getWiFiAuthFailSSID() const {
    return _wifiAuthFailSSID;
}

IPAddress NetworkManager::getWiFiIP() const {
    return WiFi.localIP();
}

IPAddress NetworkManager::getWiFiAPIP() const {
    return WiFi.softAPIP();
}

wifi_mode_t NetworkManager::getWiFiMode() const {
    return WiFi.getMode();
}

uint8_t* NetworkManager::getWiFimacAddress(uint8_t* mac) {
    return WiFi.macAddress(mac);
}

String NetworkManager::getWiFimacAddress(void) const {
    return WiFi.macAddress();
}

// Ethernet methods
bool NetworkManager::ethernetConnect(eth_phy_type_t type, uint8_t phy_addr, uint8_t mdc, uint8_t mdio, int power, eth_clock_mode_t clock_mode, bool use_mac_from_efuse) {
    _ethernetMode = true;
    Serial.println("[NM] Setting up Ethernet...");

    #if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
        // SDK 5.x (Arduino SDK 3.x)
        #pragma message("Compiling ETH init: SDK 5.x (Arduino core 3.x)")
        return ETH.begin(type, phy_addr, mdc, mdio, power, clock_mode, use_mac_from_efuse);
    #else
        // SDK 4.x (Arduino SDK 2.x)
        #pragma message("Compiling ETH init: SDK 4.x (Arduino core 2.x)")
        return ETH.begin(phy_addr, power, mdc, mdio, type, clock_mode, use_mac_from_efuse);
    #endif
}

bool NetworkManager::setEthernetIP(const String& staticIP, const String& gateway, const String& subnet, const String& dns1, const String& dns2) {
    if (staticIP.isEmpty()) {
        return false;
    }

    IPAddress ip, gw, sn, d1, d2;
    if (!ip.fromString(staticIP) || !gw.fromString(gateway) || !sn.fromString(subnet)) {
        Serial.println("[NM] Invalid static IP configuration");
        return false;
    }

    if (!dns1.isEmpty() && d1.fromString(dns1)) {
        if (!dns2.isEmpty() && d2.fromString(dns2)) {
            ETH.config(ip, gw, sn, d1, d2);
        } else {
            ETH.config(ip, gw, sn, d1);
        }
    } else {
        ETH.config(ip, gw, sn);
    }

    Serial.println("[NM] Ethernet static IP: " + staticIP);
    return true;
}

IPAddress NetworkManager::getEthernetIP() const {
    return ETH.localIP();
}

String NetworkManager::getEthernetMACAddress() const {
    return ETH.macAddress();
}

// Check if network is available
bool NetworkManager::isConnected() const {
    return isWiFiConnected() || isEthernetConnected() || isModemConnected();
}

// Check if WiFi is connected
bool NetworkManager::isWiFiConnected() const {
    return _wifiSTAmode ? WiFi.status() == WL_CONNECTED : false;
}

bool NetworkManager::isWifiAPActive() const {
    return _wifiAPmode;
}

bool NetworkManager::hasActiveInterface() const {
    return _wifiSTAmode || _wifiAPmode || _ethernetMode;
}

// Check if Ethernet is connected
bool NetworkManager::isEthernetConnected() const {
    return _ethernetMode && _ethernetConnected && ETH.linkUp();
}

// Check if Modem is connected
bool NetworkManager::isModemConnected() const {
    // Implement Modem connection check logic here
    return false;
}
