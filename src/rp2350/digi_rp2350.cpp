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

/*
 * RP2350 digipeater — lean port of DIGI_Utils (src/digi_utils.cpp).
 * Computes the WIDEn-N-rewritten packet to re-transmit over RF. The actual TX
 * is done by the caller (loraTask, which owns the radio) via
 * LoRa_Utils::sendNewPacket(), so this module never touches the radio or W5500.
 */
#include "digi_rp2350.h"
#include "configuration.h"
#include "station_rp2350.h"

extern Configuration Config;
// Backup digi running right now (Config.digi.backupDigiMode ticked and APRS-IS
// down); set by netTask in main.cpp, the RP2350 counterpart of the ESP32 global
// backupDigiMode in LoRa_APRS_iGate.cpp.
extern volatile bool g_backupDigi;

namespace {

String stationCall() {
    return Config.tacticalCallsign.length() ? Config.tacticalCallsign : Config.callsign;
}

// strip any residual on-air header bytes ('<' 0xFF 0x01) appended to the payload
String checkForStartingBytes(const String& packet) {
    int idx = packet.indexOf("\x3c\xff\x01");
    return (idx != -1) ? packet.substring(0, idx) : packet;
}

// Drop used WIDE1*/WIDE2* hops, matching whole path tokens only (port of
// DIGI_Utils::cleanPath).
String cleanPath(const String& path) {
    String result;
    unsigned int start = 0;
    while (true) {
        int delim = path.indexOf(',', start);
        int end = (delim == -1) ? path.length() : delim;
        String token = path.substring(start, end);
        if (token != "WIDE1*" && token != "WIDE2*") {
            if (result.length() > 0) result += ",";
            result += token;
        }
        if (delim == -1) break;
        start = delim + 1;
    }
    return result;
}

// Offset of `token` as a whole comma-separated path element, or -1 (port of
// DIGI_Utils' pathTokenIndex).
int pathTokenIndex(const String& path, const String& token) {
    unsigned int start = 0;
    while (start < path.length()) {
        int end = path.indexOf(",", start);
        if (end == -1) end = path.length();
        if (path.substring(start, end) == token) return start;
        start = end + 1;
    }
    return -1;
}

// Port of DIGI_Utils::processMode3Path: digipeat only when our own callsign is
// listed (unused) in the path, keeping the rest of the path intact and marking
// our token with '*'. Every token before ours must already be marked.
String processMode3Path(const String& path, const String& call) {
    int  start = 0;
    bool prevTokensAllStar = true;
    int  ownTokenEnd = -1;

    while (start < (int)path.length()) {
        int delim = path.indexOf(',', start);
        if (delim == -1) delim = path.length();

        String token   = path.substring(start, delim);
        bool tokenIsOwn = (token == call) || (token == call + "*");
        bool tokenStar  = token.endsWith("*");

        if (tokenIsOwn) {
            if (tokenStar) return "";                   // already digipeated by us
            if (!prevTokensAllStar) return "";          // earlier hops must be marked
            ownTokenEnd = delim;
            break;
        }

        if (!tokenStar) prevTokensAllStar = false;
        start = delim + 1;
    }

    if (ownTokenEnd == -1) return "";
    return cleanPath(path.substring(0, ownTokenEnd)) + "*" + path.substring(ownTokenEnd);
}

// Port of DIGI_Utils::buildPacket, non-crossFreq / non-thirdParty branch only.
// `packet` is the headerless "SENDER>PATH:payload"; `path` is the part after the
// first comma in PATH (e.g. "WIDE1-1" or "WIDE2-2").
String buildPacket(const String& path, const String& packet) {
    String call      = stationCall();
    int    colon     = packet.indexOf(':');
    int    digiMode  = Config.digi.mode;
    String tempPath  = path;

    if (tempPath.indexOf("WIDE1-1") != -1 && (digiMode == 1 || digiMode == 2 || g_backupDigi)) {
        if (tempPath.indexOf('*') != -1) return "";          // '*' shouldn't precede WIDE1-1
        if (pathTokenIndex(tempPath, "WIDE1-1") != 0) return "";  // WIDE1-1 must be the first hop
        tempPath = call + "*" + tempPath.substring(7);
    } else if (tempPath.indexOf("WIDE2-") != -1 && digiMode == 2) {
        tempPath = cleanPath(path);
        int idx = pathTokenIndex(tempPath, "WIDE2-1");
        if (idx != -1) {
            tempPath = tempPath.substring(0, idx) + call + "*" + tempPath.substring(idx + 7);
        } else {
            idx = pathTokenIndex(tempPath, "WIDE2-2");
            if (idx == -1) return "";                        // WIDE2-3+ unsupported
            tempPath = tempPath.substring(0, idx) + call + "*,WIDE2-1" + tempPath.substring(idx + 7);
        }
    } else if (digiMode == 3) {                              // own-callsign path digi
        tempPath = processMode3Path(tempPath, call);
        if (tempPath == "") return "";
    } else {
        return "";
    }

    String out = packet.substring(0, packet.indexOf(',') + 1);   // "SENDER>APxxxx,"
    out += tempPath;
    out += checkForStartingBytes(packet.substring(colon));       // ":payload"
    return out;
}

// Port of DIGI_Utils::generateDigipeatedPacket, non-thirdParty / non-crossFreq.
String generateDigipeatedPacket(const String& packet) {
    int gt    = packet.indexOf('>');
    int colon = packet.indexOf(':');
    if (gt < 0 || colon <= gt) return "";
    String hdr = packet.substring(gt + 1, colon);    // "APxxxx,WIDE1-1,..."
    int comma  = hdr.indexOf(',');
    int digiMode = Config.digi.mode;
    bool backup  = g_backupDigi;

    if (comma <= 2) return "";                        // no path -> nothing to consume
    String path = hdr.substring(comma + 1);

    if (digiMode == 1 || backup) {                    // WIDE1-1 fill-in digi
        return (path.indexOf("WIDE1-1") != -1) ? buildPacket(path, packet) : "";
    }
    if (digiMode == 2) {                              // WIDE2-n (+ WIDE1-1) digi
        int w1 = path.indexOf("WIDE1-1");
        int w2 = path.indexOf("WIDE2-");
        bool hasW1 = w1 != -1, hasW2 = w2 != -1;
        if (hasW1 && hasW2 && w2 < w1) return "";     // WIDE1 must precede WIDE2
        if (hasW1 || hasW2) return buildPacket(path, packet);
    }
    if (digiMode == 3) {                              // repeat only if we are in the path
        if (path.indexOf(stationCall()) != -1) return buildPacket(path, packet);
    }
    return "";
}

}  // namespace

namespace Digi {

bool enabled() {
    // Digi modes (upstream V4.0.0 numbering): 1 = WIDE1-1 fill-in, 2 = WIDE2-n,
    // 3 = own-callsign path. CrossFreq digipeating is not ported.
    return (Config.digi.mode >= 1 && Config.digi.mode <= 3) || g_backupDigi;
}

String process(const String& rawPacket) {
    if (!enabled()) return "";
    if (rawPacket.length() < 5) return "";

    String packet = rawPacket.substring(3);                 // drop 3-byte LoRa-APRS header
    int gt = packet.indexOf('>');
    if (gt < 3) return "";
    int colon = packet.indexOf(':');
    if (colon < gt) return "";
    String sender = packet.substring(0, gt);

    // NOGATE in the path is not repeated (as DIGI_Utils::processLoRaPacket). RFONLY
    // only keeps a packet off APRS-IS, so it is still digipeated.
    String hdr = packet.substring(gt + 1, colon);           // "APxxxx,WIDE1-1,..."
    int comma  = hdr.indexOf(',');
    if (comma > 2 && hdr.substring(comma + 1).indexOf("NOGATE") >= 0) return "";

    String call = stationCall();
    if (sender == call) return "";                          // never repeat ourselves
    if (Config.tacticalCallsign.length() == 0 && !Station::callsignIsValid(sender)) return "";

    // NOTE: duplicate filtering + blacklist are applied upstream in loraTask
    // (Station::isDuplicate / isBlacklisted), shared with the gate path.
    return generateDigipeatedPacket(packet);
}

}  // namespace Digi
