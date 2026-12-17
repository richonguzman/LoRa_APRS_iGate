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
 * RP2350 query responder — lean port of QUERY_Utils (src/query_utils.cpp).
 * Answers RF-borne APRS message queries directed at our callsign. Replies/acks
 * go through the Station anti-collision output buffer. loraTask context only.
 */
#include "query_rp2350.h"
#include "configuration.h"
#include "station_rp2350.h"

extern Configuration Config;

// Signal stats of the last RX, set by lora_utils_rp2350.cpp.
extern int   rssi;
extern float snr;
extern int   freqError;

// Records an incoming APRS message addressed to us (main.cpp -> netTask store,
// served at GET /messages.json). Called from loraTask.
extern void onIncomingMessage(const String &from, const String &text);

static const char *IGATE_VERSION = "RP2350 LoRa iGate v0.1";

namespace {

// Build the APRS message envelope addressed back to `station`:
//   CALL>APLRG1,RFONLY[,PATH]::STATION   :   (9-char padded addressee, RFONLY so
// the reply is not gated). Caller appends the message body.
// `gateable` drops the RFONLY tag so a neighbouring iGate may put the reply on
// APRS-IS: used for third-party traffic, whose originator is not on our RF
// (same rule as upstream's APRS_IS_Utils::processReceivedLoRaMessage).
String envelope(const String& station, bool gateable = false) {
    String s = Config.callsign;
    s += ">APLRG1";
    if (!gateable) s += ",RFONLY";
    if (Config.beacon.path.length()) { s += ','; s += Config.beacon.path; }
    s += "::";
    String padded = station;
    for (int i = station.length(); i < 9; i++) padded += ' ';
    s += padded;
    s += ':';
    return s;
}

// Compose the answer text for a query, or "" if unsupported. Manager-only remote
// management commands (Config.remoteManagement managers) are honored when `sender`
// is a manager. Our queries arrive over RF only, so rfOnly is always satisfied.
String answerFor(const String& query, const String& sender) {
    String q = query;
    q.toUpperCase();
    // --- public queries ---
    if (q == "?APRS?" || q == "?" || q == "HELP")
        return "?APRSV ?APRSP ?APRSL ?APRSSR";
    if (q == "?APRSV")
        return String(IGATE_VERSION);
    if (q == "?APRSP")
        return "iGate QTH: " + String(Config.beacon.latitude, 2) + " " + String(Config.beacon.longitude, 2);
    if (q == "?APRSL") {
        String list = Station::heardListString();
        if (list.length() == 0)
            return "No Station Listened in the last " + String(Config.rememberStationTime) + " min.";
        return list;
    }
    if (q == "?APRSSR") {
        char buf[40];
        snprintf(buf, sizeof(buf), " %ddBm / %.2fdB / %dHz", rssi, (double)snr, freqError);
        return String(buf);
    }
    // --- manager-only remote management ---
    if (Station::isManager(sender)) {
        if (q.startsWith("?TX=ON")) {
            if (Config.loramodule.txActive) return "TX was ON";
            Config.loramodule.txActive = true;
            return "TX=ON";
        }
        if (q.startsWith("?TX=OFF")) {
            if (!Config.loramodule.txActive) return "TX was OFF";
            Config.loramodule.txActive = false;
            return "TX=OFF";
        }
        if (q.startsWith("?TX=?"))
            return Config.loramodule.txActive ? "TX=ON" : "TX=OFF";
        if (q.startsWith("?COMMIT")) {
            Config.writeFile();
            return "New Config Saved";
        }
    }
    return "";
}

}  // namespace

namespace Query {

bool handleMessage(const String& body, const String& sender) {
    // Third-party packet ("GATE>PATH:}ORIGINAL>PATH,TCPIP,GATE*::ADDRESSEE:text"):
    // a message another iGate pulled off APRS-IS and re-transmitted on RF. Unwrap
    // it so the message is credited to the ORIGINAL sender instead of the station
    // that repeated it (same detection as DIGI_Utils::processLoRaPacket upstream).
    String packet     = body;
    String from       = sender;
    bool   thirdParty = false;
    int    fc         = body.indexOf(':');
    if (fc > 5 && fc < (int)body.length() - 1 && body[fc + 1] == '}' && body.indexOf("TCPIP") > 0) {
        thirdParty = true;
        packet     = body.substring(body.indexOf(":}") + 2);
        int gt     = packet.indexOf('>');
        if (gt <= 0) return false;
        from       = packet.substring(0, gt);
    }

    int dc = packet.indexOf("::");
    if (dc <= 10) return false;                              // not an APRS message

    String addresseeAndMsg = packet.substring(dc + 2);
    int firstColon = addresseeAndMsg.indexOf(':');
    if (firstColon < 0) return false;
    String addressee = addresseeAndMsg.substring(0, firstColon);
    addressee.trim();
    if (addressee != Config.callsign) return false;          // not for us

    // Our own message handed back by an APRS-IS gateway: consume it (so it is
    // neither gated nor digipeated again) but don't log it or ack ourselves.
    if (from == Config.callsign) return true;

    String text = addresseeAndMsg.substring(firstColon + 1); // message text (+ optional {msgid})

    // ack any message that carries a {msgid}
    int brace = text.indexOf('{');
    String msgText = (brace > 0) ? text.substring(0, brace) : text;

    onIncomingMessage(from, msgText);                        // log it for the web UI
    // ack id = text after the LAST '{' ("hola{MM}AA" -> "MM}AA", APRS 1.2c reply-acks);
    // an empty id means no ack was requested (upstream's generateAckMessage)
    String ackId = (brace > 0) ? text.substring(text.lastIndexOf('{') + 1) : "";
    ackId.trim();
    if (ackId.length()) {
        String ack = envelope(from, thirdParty);
        ack += "ack";
        ack += ackId;
        Station::enqueueTx(ack, false);
        Serial.println("[query] ack -> " + from + (thirdParty ? " (3rd party, " : " (") + ackId + ")");
    }

    String upperText = msgText;
    upperText.toUpperCase();
    if (msgText.startsWith("?") || upperText == "HELP") {   // it's a query ("HELP" needs no '?')
        String answer = answerFor(msgText, from);
        answer.trim();
        if (answer.length()) {
            String reply = envelope(from, thirdParty);
            reply += answer;
            reply += " *";                                  // random 2-char tag (matches upstream)
            reply += char(random(97, 123));
            reply += char(random(97, 123));
            reply += '*';
            Station::enqueueTx(reply, false);
            Serial.println("[query] " + msgText + " -> " + from + ": " + answer);
        }
        return true;                                        // query handled: don't gate/digipeat
    }
    // Plain message addressed to us: consumed locally (recorded + acked above).
    // Return true so it is NOT gated to APRS-IS nor digipeated — a message "for
    // me" is not pass-through traffic. Messages to OTHER stations still gate/digi
    // normally (this function returns false early for them). To put a message on
    // APRS-IS, the sender uses the "Send via APRS-IS (TCP)" path explicitly.
    return true;
}

}  // namespace Query
