// Custom scripts

let currentSettings = null;

function backupSettings() {
    const data =
        "data:text/json;charset=utf-8," +
        encodeURIComponent(JSON.stringify(currentSettings));
    const a = document.createElement("a");
    a.setAttribute("href", data);
    a.setAttribute("download", "iGateConfigurationBackup.json");
    a.click();
}

document.getElementById("backup").onclick = backupSettings;

document.getElementById("restore").onclick = function (e) {
    e.preventDefault();

    document.querySelector("input[type=file]").click();
};

document.querySelector("input[type=file]").onchange = function () {
    const files = document.querySelector("input[type=file]").files;

    if (!files.length) return;

    const file = files.item(0);

    const reader = new FileReader();
    reader.readAsText(file);
    reader.onload = () => {
        const data = JSON.parse(reader.result);

        loadSettings(data);
    };
};

function fetchSettings(retries = 2) {
    fetch("/configuration.json")
        .then((response) => response.json())
        .then((settings) => {
            loadSettings(settings);
        }, (err) => {
            // fetch or JSON failed: a board short of sockets (RP2350 + W5100S) refuses
            // connections while it serves another one, so try again before giving up
            if (retries > 0) {
                setTimeout(() => fetchSettings(retries - 1), 1000);
                return;
            }
            throw err;
        })
        .catch((err) => {
            console.error(err);

            alert(`Failed to load configuration`);
        });
}


function loadSettings(settings) {
    currentSettings = settings;
    // General
    document.getElementById("callsign").value                           = String(settings.callsign ?? "").replace(/\s+/g, "");
    document.getElementById("tacticalCallsign").value                   = String(settings.tacticalCallsign ?? "").replace(/\s+/g, "");
    document.getElementById("beacon.comment").value                     = settings.beacon.comment;
    document.getElementById("beacon.rfCommentEveryXBeacons").value      = settings.beacon.rfCommentEveryXBeacons;
    document.getElementById("beacon.path").value                        = settings.beacon.path;
    document.getElementById("beacon.symbol").value                      = settings.beacon.symbol;
    document.getElementById("beacon.overlay").value                     = settings.beacon.overlay;
    document.getElementById("personalNote").value                       = settings.personalNote;
    document.getElementById("action.symbol").value                      = settings.beacon.overlay + settings.beacon.symbol;

    // Networks
    document.querySelector(".list-networks").innerHTML                  = "";
    (settings.wifi.AP || []).forEach((network) => addNetworkElement(network));
    document.getElementById("startupDelay").value                       = settings.other.startupDelay;

    // APRS-IS
    document.getElementById("aprs_is.active").checked                   = settings.aprs_is.active;
    document.getElementById("aprs_is.messagesToRF").checked             = settings.aprs_is.messagesToRF;
    document.getElementById("aprs_is.objectsToRF").checked              = settings.aprs_is.objectsToRF;
    document.getElementById("aprs_is.is2Metadata").checked              = settings.aprs_is.is2Metadata;
    document.getElementById("aprs_is.server").value                     = settings.aprs_is.server;
    document.getElementById("aprs_is.port").value                       = settings.aprs_is.port;
    document.getElementById("aprs_is.filter").value                     = settings.aprs_is.filter;
    document.getElementById("aprs_is.passcode").value                   = String(settings.aprs_is.passcode ?? "").replace(/\s+/g, "");
    APRSISCheckbox.checked      = settings.aprs_is.active;
    APRSISGateMessages.disabled = !APRSISCheckbox.checked;
    APRSISGateObjects.disabled  = !APRSISCheckbox.checked;
    APRSISMetadata.disabled     = !APRSISCheckbox.checked;
    APRSISServer.disabled       = !APRSISCheckbox.checked;
    APRSISPort.disabled         = !APRSISCheckbox.checked;
    APRSISPasscode.disabled     = !APRSISCheckbox.checked;
    APRSISFilter.disabled       = !APRSISCheckbox.checked;

    // Beacon
    document.getElementById("beacon.latitude").value                    = settings.beacon.latitude;
    document.getElementById("beacon.longitude").value                   = settings.beacon.longitude;
    document.getElementById("beacon.interval").value                    = settings.beacon.interval;
    document.getElementById("other.rememberStationTime").value          = settings.other.rememberStationTime;
    document.getElementById("beacon.sendViaAPRSIS").checked             = settings.beacon.sendViaAPRSIS;

    document.getElementById("beacon.sendViaRF").checked                 = settings.beacon.sendViaRF;
    document.getElementById("beacon.beaconFreq").value                  = settings.beacon.beaconFreq;
    BeaconingViaRFCheckbox.checked  = settings.beacon.sendViaRF;
    BeaconingFrequency.disabled     = !BeaconingViaRFCheckbox.checked;

    document.getElementById("beacon.statusActive").checked              = settings.beacon.statusActive;
    document.getElementById("beacon.statusPacket").value                = settings.beacon.statusPacket;
    StatusCheckbox.checked  = settings.beacon.statusActive;
    StatusPacket.disabled   = !StatusCheckbox.checked;

    document.getElementById("beacon.gpsActive").checked                 = settings.beacon.gpsActive;
    document.getElementById("beacon.ambiguityLevel").value              = settings.beacon.ambiguityLevel;

    // Black List
    document.getElementById("blacklist").value                          = settings.blacklist;

    // Digi
    document.getElementById("digi.mode").value                          = settings.digi.mode;
    document.getElementById("digi.ecoMode").value                       = settings.digi.ecoMode;
    document.getElementById("digi.backupDigiMode").checked              = settings.digi.backupDigiMode;

    // LoRa
    document.getElementById("lora.rxActive").checked                    = settings.lora.rxActive;
    document.getElementById("lora.rxFreq").value                        = settings.lora.rxFreq;
    document.getElementById("lora.rxSpreadingFactor").value             = settings.lora.rxSpreadingFactor;
    document.getElementById("lora.rxCodingRate4").value                 = settings.lora.rxCodingRate4;
    document.getElementById("lora.rxSignalBandwidth").value             = settings.lora.rxSignalBandwidth;
    LoRaRxCheckbox.checked = settings.lora.rxActive;
    LoRaRxFreq.disabled             = !LoRaRxCheckbox.checked;
    LoRaRxSpreadingFactor.disabled  = !LoRaRxCheckbox.checked;
    LoRaRxCodingRate.disabled       = !LoRaRxCheckbox.checked;
    LoRaRxSignalBandwidth.disabled  = !LoRaRxCheckbox.checked;

    document.getElementById("lora.txActive").checked                    = settings.lora.txActive;
    document.getElementById("lora.txFreq").value                        = settings.lora.txFreq;
    document.getElementById("lora.txSpreadingFactor").value             = settings.lora.txSpreadingFactor;
    document.getElementById("lora.txCodingRate4").value                 = settings.lora.txCodingRate4;
    document.getElementById("lora.txSignalBandwidth").value             = settings.lora.txSignalBandwidth;
    document.getElementById("lora.power").value                         = settings.lora.power;
    document.getElementById("lora.cadActive").checked                   = settings.lora.cadActive;
    LoRaTxCheckbox.checked = settings.lora.txActive;
    LoRaTxFreq.disabled             = !LoRaTxCheckbox.checked;
    LoRaTxSpreadingFactor.disabled  = !LoRaTxCheckbox.checked;
    LoRaTxCodingRate.disabled       = !LoRaTxCheckbox.checked;
    LoRaTxSignalBandwidth.disabled  = !LoRaTxCheckbox.checked;
    LoRaPower.disabled              = !LoRaTxCheckbox.checked;
    LoRaCadActive.disabled          = !LoRaTxCheckbox.checked;

    // Display
    document.getElementById("display.alwaysOn").checked                 = settings.display.alwaysOn;
    document.getElementById("display.turn180").checked                  = settings.display.turn180;
    document.getElementById("display.timeout").value                    = settings.display.timeout;
    DisplayAlwaysOnCheckbox.checked = settings.display.alwaysOn;
    DisplayTimeout.disabled         = DisplayAlwaysOnCheckbox.checked;

    // BATTERY
    document.getElementById("battery.sendInternalVoltage").checked      = settings.battery.sendInternalVoltage;
    document.getElementById("battery.monitorInternalVoltage").checked   = settings.battery.monitorInternalVoltage;
    document.getElementById("battery.internalSleepVoltage").value       = settings.battery.internalSleepVoltage.toFixed(1);
    MonitorInternalVoltageCheckbox.checked  = settings.battery.monitorInternalVoltage;
    MonitorInternalSleepVoltage.disabled    = !MonitorInternalVoltageCheckbox.checked;

    document.getElementById("battery.sendExternalVoltage").checked      = settings.battery.sendExternalVoltage;
    document.getElementById("battery.useExternalI2CSensor").checked     = settings.battery.useExternalI2CSensor;
    document.getElementById("battery.externalVoltagePin").value         = settings.battery.externalVoltagePin;
    document.getElementById("battery.voltageDividerR1").value           = settings.battery.voltageDividerR1.toFixed(1);
    document.getElementById("battery.voltageDividerR2").value           = settings.battery.voltageDividerR2.toFixed(1);
    SendExternalVoltageCheckbox.checked     = settings.battery.sendExternalVoltage;
    UseExternalI2CSensorCheckbox.disabled   = !SendExternalVoltageCheckbox.checked;
    ExternalVoltagePin.disabled             = !SendExternalVoltageCheckbox.checked || UseExternalI2CSensorCheckbox.checked;
    ExternalVoltageDividerR1.disabled       = !SendExternalVoltageCheckbox.checked || UseExternalI2CSensorCheckbox.checked;
    ExternalVoltageDividerR2.disabled       = !SendExternalVoltageCheckbox.checked || UseExternalI2CSensorCheckbox.checked;


    document.getElementById("battery.monitorExternalVoltage").checked   = settings.battery.monitorExternalVoltage;
    document.getElementById("battery.externalSleepVoltage").value       = settings.battery.externalSleepVoltage.toFixed(1);
    MonitorExternalVoltageCheckbox.checked  = settings.battery.monitorExternalVoltage;
    MonitorExternalSleepVoltage.disabled    = !MonitorExternalVoltageCheckbox.checked;

    document.getElementById("battery.sendVoltageAsTelemetry").checked   = settings.battery.sendVoltageAsTelemetry;

    // TELEMETRY WX SENSOR
    document.getElementById("wxsensor.active").checked                  = settings.wxsensor.active;
    document.getElementById("wxsensor.heightCorrection").value          = settings.wxsensor.heightCorrection;
    document.getElementById("wxsensor.temperatureCorrection").value     = settings.wxsensor.temperatureCorrection.toFixed(1);
    TelemetryCheckbox.checked           = settings.wxsensor.active;
    TelemetryHeightCorrection.disabled  = !TelemetryCheckbox.checked;
    TelemetryTempCorrection.disabled    = !TelemetryCheckbox.checked;

    // SYSLOG
    document.getElementById("syslog.active").checked                    = settings.syslog.active;
    document.getElementById("syslog.server").value                      = settings.syslog.server;
    document.getElementById("syslog.port").value                        = settings.syslog.port;
    document.getElementById("syslog.logBeaconOverTCPIP").checked        = settings.syslog.logBeaconOverTCPIP;
    SyslogCheckbox.checked          = settings.syslog.active;
    SyslogServer.disabled           = !SyslogCheckbox.checked;
    SyslogPort.disabled             = !SyslogCheckbox.checked;
    SyslogBeaconOverTCPIP.disabled  = !SyslogCheckbox.checked;

    // TNC
    if (settings.tnc) {
        document.getElementById("tnc.enableServer").checked             = settings.tnc.enableServer;
        document.getElementById("tnc.enableSerial").checked             = settings.tnc.enableSerial;
        document.getElementById("tnc.acceptOwn").checked                = settings.tnc.acceptOwn;
        document.getElementById("tnc.aprsBridgeActive").checked         = settings.tnc.aprsBridgeActive;
        document.getElementById("tnc.kissProtocol").value                = settings.tnc.kissProtocol ? "KISS" : "TNC2";
    }

    // MQTT
    document.getElementById("mqtt.active").checked                      = settings.mqtt.active;
    document.getElementById("mqtt.server").value                        = settings.mqtt.server;
    document.getElementById("mqtt.topic").value                         = settings.mqtt.topic;
    document.getElementById("mqtt.username").value                      = settings.mqtt.username;
    document.getElementById("mqtt.password").value                      = settings.mqtt.password;
    document.getElementById("mqtt.port").value                          = settings.mqtt.port;
    document.getElementById("mqtt.beaconOverMqtt").checked              = settings.mqtt.beaconOverMqtt;
    MqttCheckbox.checked        = settings.mqtt.active;
    MqttServer.disabled         = !MqttCheckbox.checked;
    MqttTopic.disabled          = !MqttCheckbox.checked;
    MqttUsername.disabled       = !MqttCheckbox.checked;
    MqttPassword.disabled       = !MqttCheckbox.checked;
    MqttPort.disabled           = !MqttCheckbox.checked;
    MqttBeaconOverMqtt.disabled = !MqttCheckbox.checked;

    // Reboot
    document.getElementById("other.rebootMode").checked                 = settings.other.rebootMode;
    document.getElementById("other.rebootModeTime").value               = settings.other.rebootModeTime;
    RebootModeCheckbox.checked  = settings.other.rebootMode;
    RebootModeTime.disabled     = !RebootModeCheckbox.check;

    // WiFi Auto AP
    document.getElementById("wifi.autoAP.enabled").checked              = settings.wifi.autoAP.enabled;
    document.getElementById("wifi.autoAP.password").value               = settings.wifi.autoAP.password;
    document.getElementById("wifi.autoAP.timeout").value                = settings.wifi.autoAP.timeout;
    toggleWiFiAutoAPFields();

    // OTA
    document.getElementById("ota.username").value                       = settings.ota.username;
    document.getElementById("ota.password").value                       = settings.ota.password;

    // Webadmin
    document.getElementById("webadmin.active").checked                  = settings.webadmin.active;
    document.getElementById("webadmin.username").value                  = settings.webadmin.username;
    document.getElementById("webadmin.password").value                  = settings.webadmin.password;
    WebadminCheckbox.checked    = settings.webadmin.active;
    WebadminUsername.disabled   = !WebadminCheckbox.check;
    WebadminPassword.disabled   = !WebadminCheckbox.check;

    // Management over APRS
    document.getElementById("remoteManagement.managers").value          = settings.remoteManagement.managers;
    document.getElementById("remoteManagement.rfOnly").checked          = settings.remoteManagement.rfOnly;

    // NTP
    document.getElementById("ntp.server").value                         = settings.ntp.server;
    document.getElementById("ntp.gmtCorrection").value                  = settings.ntp.gmtCorrection;

    applyWiredBuildUi(settings);    // RP2350 + Ethernet build (see bottom of this file)
    clampOutOfRangeInputs();        // keep the form submittable (see bottom of this file)

    updateImage();
}

function showToast(message) {
    const el = document.querySelector('#toast');

    el.querySelector('.toast-body').innerHTML = message;

    (new bootstrap.Toast(el)).show();
}

document.getElementById('send-beacon').addEventListener('click', function (e) {
    e.preventDefault();

    fetch("/action?type=send-beacon", { method: "POST" });

    showToast("Your beacon will be sent in a moment. <br> <u>This action will be ignored if you have APRSIS and LoRa TX disabled!</u>");
});

document.getElementById('reboot').addEventListener('click', function (e) {
    e.preventDefault();

    fetch("/action?type=reboot", { method: "POST" });

    showToast("Your device will be rebooted in a while");
});

function updateImage() {
    const value = document.getElementById("beacon.overlay").value + document.getElementById("beacon.symbol").value;

    const image = document.querySelector("img");

    switch (value) {
        case "L&":
            image.src =
                "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAHgAAAB4CAYAAAA5ZDbSAAAACXBIWXMAAAsTAAALEwEAmpwYAAAAAXNSR0IArs4c6QAAAARnQU1BAACxjwv8YQUAAAQ6SURBVHgB7d0/axRBGMfx50IMWPoKkpA02gUsLfZdqOCLOPBFWAliHbCUVNpaxQNrIY0WVjZaJlUsIsZ5uDu9bGb/zMwzs/PM/L7wIG4Ocflwl7ndvVsihBBCmTajunpk5uHG33+aOSGkvhdmLs1cW+bKzDEhle2a+UZ22Pacrx6PlMRYXc/arrkkIKvIBxfISgrBBXLmSeACOdMkcYGcWTFwgZxJMXGBPHEpcIE8USlxgSzcbGD2KD0ukIXKGRfIAuWOC+TANOACOSAtuEAemQ10a2P2KV9cIA+0ZZltMzurOaT8cYHcUx+wJlwgd9QFrBEXyJZswAekFxfIrdq4GhZUQO7Itlq+QzoXVEC21AdcIm51yF3AJeNWhWwDLmFBBeRVmg4/Atmj2nGLR/bCbZrm2qWx/+7Ekwx5i9LGO/XFzF2qO97/r5QAOSUwcG+WBDkVMHDtRUdOAcz/ed4J4NqLihwbGLjjioYcExi4bkVBjgUMXL/EkWMAAzcsUWRpYODKJIYsCQxc2USQpYCBG6dgZAlg4MYtCDkUGLhp8kYOAQZu2ryQfYGT4S7PAKJVzsg+wEmfubNZbd+XOpgTsiswXpbzaDSyCzBw82oU8lhg4ObZIPIYYODmXS/yEDBwdcQ+72w/6AMGrq6OaHnLghv1AQNXX6/bG7qAPxNwNbbf3mAD5qf5EaEisgG/IVRMNuA9QsVkA94mpLWP7Q2pP5uE4vayvQHA5bQw86m90Qb8i5C22Kyx/cAG/IGQphj3ftcPbcBzM78JaWiN+73rATZgfvAzWn4SHeXbIC7Xtcg6MfOUgJxro3C5vlU0kPNsNC439DYJyHnlhMuNeR8M5DxyxuXGHugA8rR54XIuR7KAPE3euJzroUogpy0Il/M5Fg3kNAXjcr4nG4AcNxFcLuTc78nqz7e0/A7KLDo9PbV+nkn6Q2xnZ2c0n88pQmK4XOjJ/eyQm6YhxYnichLng/FyLZM4Lid1wh/IYUXB5SSv6ACyX9FwOelLdoDsVlRcLsY1WUAeV3RcLtZFd0Duj3EfUGRcLuZVlUC2lwyXi32Re/D75IuLC1osFtYDFXxAo73dts21MV/8wgc6PEqKm7LHZv5QnndASTV8p5U9unl7oaJ6QvUi23CLA+YdqhGZcQ/Jfmu/olrvVE3Ia9wdqgB4sxp+JzPuPv2/+XV1lYzcxq32Q34lvlzbcKsF5h0vCZlxD+g2btXApSCvF1TbBOB/ba4oNSOvn7lr3KpWzC5pXHgVf4RKOk3P5CqOUEmn5eW6CxfAA2n4ndyHC+AR5YwMXOFyWngx7i4h8XJABm7kpkQGbqKmQAZu4lIiA3eiUiADd+JiIgM3k2IgAzezJJGBm2kSyMDNvBBk4CrJBxm4ynJB/kHAVRnf3OucumGvzBxTBZV+eouhn5u5t7HtvZlXhBBCCCEUsb+qGDWF0d8l5AAAAABJRU5ErkJggg==";
            break;
        case "L#":
            image.src =
                "data:image/png;base64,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";
            break;
        case "L_":
            image.src =
                "data:image/png;base64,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";
            break;
        case "La":
            image.src =
                "data:image/png;base64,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";
            break;
    }
}

// Beaconing Switches
const BeaconingViaRFCheckbox    = document.querySelector('input[name="beacon.sendViaRF"]');
const BeaconingFrequency        = document.querySelector('select[name="beacon.beaconFreq"]');
BeaconingViaRFCheckbox.addEventListener("change", function() {
    BeaconingFrequency.disabled = !this.checked;
});

// Status Switch
const StatusCheckbox            = document.querySelector('input[name="beacon.statusActive"]');
const StatusPacket              = document.querySelector('input[name="beacon.statusPacket"]');
StatusCheckbox.addEventListener("change", function() {
    StatusPacket.disabled       = !this.checked;
});

// APRS-IS Switches
const APRSISCheckbox            = document.querySelector('input[name="aprs_is.active"]');
const APRSISGateMessages        = document.querySelector('input[name="aprs_is.messagesToRF"]');
const APRSISGateObjects         = document.querySelector('input[name="aprs_is.objectsToRF"]');
const APRSISMetadata            = document.querySelector('input[name="aprs_is.is2Metadata"]');
const APRSISServer              = document.querySelector('input[name="aprs_is.server"]');
const APRSISPort                = document.querySelector('input[name="aprs_is.port"]');
const APRSISPasscode            = document.querySelector('input[name="aprs_is.passcode"]');
const APRSISFilter              = document.querySelector('input[name="aprs_is.filter"]');
APRSISCheckbox.addEventListener("change", function() {
    APRSISGateMessages.disabled = !this.checked;
    APRSISGateObjects.disabled  = !this.checked;
    APRSISMetadata.disabled     = !this.checked;
    APRSISServer.disabled       = !this.checked;
    APRSISPort.disabled         = !this.checked;
    APRSISPasscode.disabled     = !this.checked;
    APRSISFilter.disabled       = !this.checked;
});

// Display Switches
const DisplayAlwaysOnCheckbox   = document.querySelector('input[name="display.alwaysOn"]');
const DisplayTimeout            = document.querySelector('input[name="display.timeout"]');
DisplayAlwaysOnCheckbox.addEventListener("change", function () {
    DisplayTimeout.disabled     = this.checked;
});

// Battery Switches
const MonitorInternalVoltageCheckbox        = document.querySelector('input[name="battery.monitorInternalVoltage"]');
const MonitorInternalSleepVoltage           = document.querySelector('input[name="battery.internalSleepVoltage"]');
MonitorInternalVoltageCheckbox.addEventListener("change", function () {
    MonitorInternalSleepVoltage.disabled    = !this.checked;
});
const MonitorExternalVoltageCheckbox        = document.querySelector('input[name="battery.monitorExternalVoltage"]');
const MonitorExternalSleepVoltage           = document.querySelector('input[name="battery.externalSleepVoltage"]');
MonitorExternalVoltageCheckbox.addEventListener("change", function () {
    MonitorExternalSleepVoltage.disabled    = !this.checked;
});
const SendExternalVoltageCheckbox           = document.querySelector('input[name="battery.sendExternalVoltage"]');
const UseExternalI2CSensorCheckbox          = document.querySelector('input[name="battery.useExternalI2CSensor"]');
const ExternalVoltagePin                    = document.querySelector('input[name="battery.externalVoltagePin"]');
const ExternalVoltageDividerR1              = document.querySelector('input[name="battery.voltageDividerR1"]');
const ExternalVoltageDividerR2              = document.querySelector('input[name="battery.voltageDividerR2"]');
SendExternalVoltageCheckbox.addEventListener("change", function () {
    UseExternalI2CSensorCheckbox.disabled   = !this.checked;
    ExternalVoltagePin.disabled             = !this.checked || UseExternalI2CSensorCheckbox.checked;
    ExternalVoltageDividerR1.disabled       = !this.checked || UseExternalI2CSensorCheckbox.checked;
    ExternalVoltageDividerR2.disabled       = !this.checked || UseExternalI2CSensorCheckbox.checked;
});

UseExternalI2CSensorCheckbox.addEventListener("change", function () {
    ExternalVoltagePin.disabled             = this.checked;
    ExternalVoltageDividerR1.disabled       = this.checked;
    ExternalVoltageDividerR2.disabled       = this.checked;
});

// Telemetry Switches
const TelemetryCheckbox                 = document.querySelector('input[name="wxsensor.active"]');
const TelemetryHeightCorrection         = document.querySelector('input[name="wxsensor.heightCorrection"]');
const TelemetryTempCorrection           = document.querySelector('input[name="wxsensor.temperatureCorrection"]');
TelemetryCheckbox.addEventListener("change", function () {
    TelemetryHeightCorrection.disabled  = !this.checked;
    TelemetryTempCorrection.disabled    = !this.checked;
});

// LoRa Rx Switch
const LoRaRxCheckbox                = document.querySelector('input[name="lora.rxActive"]');
const LoRaRxFreq                    = document.querySelector('[name="lora.rxFreq"]');
const LoRaRxSpreadingFactor         = document.querySelector('[name="lora.rxSpreadingFactor"]');
const LoRaRxCodingRate              = document.querySelector('[name="lora.rxCodingRate4"]');
const LoRaRxSignalBandwidth         = document.querySelector('[name="lora.rxSignalBandwidth"]');
LoRaRxCheckbox.addEventListener("change", function () {
    LoRaRxFreq.disabled             = !this.checked;
    LoRaRxSpreadingFactor.disabled  = !this.checked;
    LoRaRxCodingRate.disabled       = !this.checked;
    LoRaRxSignalBandwidth.disabled  = !this.checked;
});

// LoRa Tx Switch
const LoRaTxCheckbox                = document.querySelector('input[name="lora.txActive"]');
const LoRaTxFreq                    = document.querySelector('[name="lora.txFreq"]');
const LoRaTxSpreadingFactor         = document.querySelector('[name="lora.txSpreadingFactor"]');
const LoRaTxCodingRate              = document.querySelector('[name="lora.txCodingRate4"]');
const LoRaTxSignalBandwidth         = document.querySelector('[name="lora.txSignalBandwidth"]');
const LoRaPower                     = document.querySelector('[name="lora.power"]');
const LoRaCadActive                 = document.querySelector('[name="lora.cadActive"]');
LoRaTxCheckbox.addEventListener("change", function () {
    LoRaTxFreq.disabled             = !this.checked;
    LoRaTxSpreadingFactor.disabled  = !this.checked;
    LoRaTxCodingRate.disabled       = !this.checked;
    LoRaTxSignalBandwidth.disabled  = !this.checked;
    LoRaPower.disabled              = !this.checked;
    LoRaCadActive.disabled          = !this.checked;
});

// Syslog Switches
const SyslogCheckbox                = document.querySelector('input[name="syslog.active"]');
const SyslogServer                  = document.querySelector('input[name="syslog.server"]');
const SyslogPort                    = document.querySelector('input[name="syslog.port"]');
const SyslogBeaconOverTCPIP         = document.querySelector('input[name="syslog.logBeaconOverTCPIP"]');
SyslogCheckbox.addEventListener("change", function () {
    SyslogServer.disabled           = !this.checked;
    SyslogPort.disabled             = !this.checked;
    SyslogBeaconOverTCPIP.disabled  = !this.checked
});

// MQTT Switches
const MqttCheckbox              = document.querySelector('input[name="mqtt.active"]');
const MqttServer                = document.querySelector('input[name="mqtt.server"]');
const MqttTopic                 = document.querySelector('input[name="mqtt.topic"]');
const MqttUsername              = document.querySelector('input[name="mqtt.username"]');
const MqttPassword              = document.querySelector('input[name="mqtt.password"]');
const MqttPort                  = document.querySelector('input[name="mqtt.port"]');
const MqttBeaconOverMqtt        = document.querySelector('input[name="mqtt.beaconOverMqtt"]');
MqttCheckbox.addEventListener("change", function () {
    MqttServer.disabled         = !this.checked;
    MqttTopic.disabled          = !this.checked;
    MqttUsername.disabled       = !this.checked;
    MqttPassword.disabled       = !this.checked;
    MqttPort.disabled           = !this.checked;
    MqttBeaconOverMqtt.disabled = !this.checked;
});

// Reboot Switches
const RebootModeCheckbox        = document.querySelector('input[name="other.rebootMode"]');
const RebootModeTime            = document.querySelector('input[name="other.rebootModeTime"]');
RebootModeCheckbox.addEventListener("change", function() {
    RebootModeTime.disabled     = !this.checked;
});

// Web Admin Switches
const WebadminCheckbox          = document.querySelector('input[name="webadmin.active"]');
const WebadminUsername          = document.querySelector('input[name="webadmin.username"]');
const WebadminPassword          = document.querySelector('input[name="webadmin.password"]');
WebadminCheckbox.addEventListener("change", function () {
    WebadminUsername.disabled   = !this.checked;
    WebadminPassword.disabled   = !this.checked;
});

// WiFi Auto AP Switches
const WiFiAutoAPCheckbox             = document.querySelector('input[name="wifi.autoAP.enabled"]');
WiFiAutoAPCheckbox.addEventListener("change", function () {
    toggleWiFiAutoAPFields();
});

function toggleWiFiAutoAPFields() {
    const isEnabled = WiFiAutoAPCheckbox.checked;
    const autoAPConfig = document.getElementById('wifi-autoap-config');
    if (autoAPConfig) autoAPConfig.style.display = isEnabled ? 'block' : 'none';
}

// WiFi networks: one row per network (SSID / passphrase / delete) with its own IP settings (DHCP or fixed IP)
const IPV4_PATTERN = "((25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9]?[0-9])\\.){3}(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9]?[0-9])";

function addNetworkElement(network = {}) {
    const networkElement = document.createElement("div");
    networkElement.classList.add("row", "network", "border-bottom", "py-2");

    const ipField = (field, label) => `
                <div class="form-floating col-6 col-md-4 px-1 mb-2">
                <input type="text" class="form-control form-control-sm" data-field="${field}" placeholder="" pattern="${IPV4_PATTERN}" inputmode="decimal">
                <label>${label}</label>
                </div>`;

    networkElement.innerHTML = `
                <div class="form-floating col-6 col-md-5 px-1 mb-2">
                <input type="text" class="form-control form-control-sm" data-field="ssid" placeholder="">
                <label>SSID</label>
                </div>
                <div class="form-floating col-6 col-md-5 px-1 mb-2">
                <input type="password" class="form-control form-control-sm" data-field="password" placeholder="">
                <label>Passphrase</label>
                </div>
                <div class="col-4 col-md-2 d-flex align-items-center justify-content-end">
                <div class="btn-group" role="group">
                    <button type="button" class="btn btn-sm btn-danger" title="Delete"><svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" fill="currentColor" class="bi bi-trash3-fill" viewBox="0 0 16 16">
            <path d="M11 1.5v1h3.5a.5.5 0 0 1 0 1h-.538l-.853 10.66A2 2 0 0 1 11.115 16h-6.23a2 2 0 0 1-1.994-1.84L2.038 3.5H1.5a.5.5 0 0 1 0-1H5v-1A1.5 1.5 0 0 1 6.5 0h3A1.5 1.5 0 0 1 11 1.5m-5 0v1h4v-1a.5.5 0 0 0-.5-.5h-3a.5.5 0 0 0-.5.5M4.5 5.029l.5 8.5a.5.5 0 1 0 .998-.06l-.5-8.5a.5.5 0 1 0-.998.06m6.53-.528a.5.5 0 0 0-.528.47l-.5 8.5a.5.5 0 0 0 .998.058l.5-8.5a.5.5 0 0 0-.47-.528M8 4.5a.5.5 0 0 0-.5.5v8.5a.5.5 0 0 0 1 0V5a.5.5 0 0 0-.5-.5"/>
        </svg><span class="visually-hidden">Delete</span></button>
                </div>
                </div>
                <div class="form-floating col-12 col-md-4 px-1 mb-2">
                <select class="form-select form-select-sm" data-field="dhcp">
                    <option value="1">DHCP (automatic)</option>
                    <option value="0">Fixed IP</option>
                </select>
                <label>IP configuration</label>
                </div>
                <div class="col-12 px-0 network-static-ip">
                <div class="row mx-0">
                ${ipField("ip", "IP address")}
                ${ipField("subnet", "Subnet mask")}
                ${ipField("gateway", "Gateway")}
                ${ipField("dns1", "DNS 1 (empty = gateway)")}
                ${ipField("dns2", "DNS 2 (optional)")}
                </div>
                </div>
            `;

    // Values set through the DOM, not the HTML string: an SSID or passphrase with quotes can't break the page
    const set = (field, value) => { networkElement.querySelector(`[data-field="${field}"]`).value = value ?? ""; };
    set("ssid",     network.ssid);
    set("password", network.password);
    set("dhcp",     network.dhcp === false ? "0" : "1");    // missing (older config) = DHCP
    set("ip",       network.ip);
    set("subnet",   network.subnet || "255.255.255.0");
    set("gateway",  network.gateway);
    set("dns1",     network.dns1);
    set("dns2",     network.dns2);

    networkElement.querySelector('[data-field="dhcp"]').addEventListener("change", () => toggleStaticIPFields(networkElement));
    networkElement.querySelector("button").addEventListener("click", () => {
        networkElement.remove();
        renumberNetworks();
    });

    document.querySelector(".list-networks").appendChild(networkElement);
    toggleStaticIPFields(networkElement);
    renumberNetworks();
}

// Fixed IP fields only shown (and sent / validated) when the network is set to Fixed IP
function toggleStaticIPFields(networkElement) {
    const isStatic = networkElement.querySelector('[data-field="dhcp"]').value === "0";
    networkElement.querySelector(".network-static-ip").classList.toggle("d-none", !isStatic);
    networkElement.querySelectorAll(".network-static-ip input").forEach((input) => {
        input.disabled = !isStatic;
        input.required = isStatic && ["ip", "subnet", "gateway"].includes(input.dataset.field);
    });
}

// Names must be wifi.AP.0, wifi.AP.1... in order: the board reads indexes 0..wifi.APs-1
function renumberNetworks() {
    document.querySelectorAll(".list-networks .network").forEach((networkElement, index) => {
        networkElement.querySelectorAll("[data-field]").forEach((input) => {
            const name = `wifi.AP.${index}.${input.dataset.field}`;
            input.name = name;
            input.id = name;
            const label = input.parentNode.querySelector("label");
            if (label) label.htmlFor = name;
        });
    });
}

document.querySelector(".new button").addEventListener("click", function () {
    addNetworkElement();
});

document
    .getElementById("action.symbol")
    .addEventListener("change", function () {
        const value = document.getElementById("action.symbol").value;

        document.getElementById("beacon.overlay").value = value[0];
        document.getElementById("beacon.symbol").value = value[1];

        updateImage();
    });


const form = document.querySelector("form");

const saveModal = new bootstrap.Modal(document.getElementById("saveModal"), {
    backdrop: "static",
    keyboard: false,
});

const savedModal = new bootstrap.Modal(
    document.getElementById("savedModal"),
    {}
);

function checkConnection() {
    const controller = new AbortController();

    setTimeout(() => controller.abort(), 2000);

    fetch("/status?_t=" + Date.now(), { signal: controller.signal })
        .then(() => {
            saveModal.hide();

            savedModal.show();

            setTimeout(function () {
                savedModal.hide();
            }, 3000);

            fetchSettings();
        })
        .catch((err) => {
            setTimeout(checkConnection, 0);
        });
}

form.addEventListener("submit", async (event) => {
    event.preventDefault();

    renumberNetworks();
    document.getElementById("wifi.APs").value =
        document.querySelectorAll(".list-networks .network").length;

    fetch(form.action, {
        method: form.method,
        body: new FormData(form),
    });

    saveModal.show();

    setTimeout(checkConnection, 2000);
});

fetchSettings();

function loadReceivedPackets(packets) {
    if (packets) {
        document.querySelector('#received-packets tbody').innerHTML = '';

        const container = document.querySelector("#received-packets tbody");

        container.innerHTML = '';

        const date = new Date();

        packets.forEach((packet) => {
            const element = document.createElement("tr");

            ['rxDate', 'rxTime', 'packet', 'RSSI', 'SNR'].forEach((field) => {
                const cell = document.createElement("td");
                cell.textContent = String(packet[field]);
                element.appendChild(cell);
            });

            container.appendChild(element);
        })
    }

    setTimeout(fetchReceivedPackets, 15000);
}

function fetchReceivedPackets() {
    fetch("/received-packets.json")
    .then((response) => response.json())
    .then((packets) => {
        loadReceivedPackets(packets);
    })
    .catch((err) => {
        console.error(err);

        console.error(`Failed to load received packets`);
    });
}

document.querySelector('a[href="/received-packets"]').addEventListener('click', function (e) {
    e.preventDefault();

    document.getElementById('received-packets').classList.remove('d-none');
    document.getElementById('configuration').classList.add('d-none');

    document.querySelector('button[type=submit]').remove();

    fetchReceivedPackets();
})


/* ---------- Stations Map (Leaflet, CDN) ---------- */

let mapInstance    = null;
let mapMarkers     = null;
let mapTimer       = null;
let mapTileErrShown = false;
let iGateLatLng    = null;
let mapAutoFitDone = false;

function escapeHtml(value) {    // shows received data as text inside HTML strings (map popups / icons)
    return String(value ?? "")
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
        .replace(/'/g, "&#39;");
}

function setMapMessage(text) {
    const el = document.getElementById("map");
    if (el) {
        el.innerHTML = `<div style="display:flex;align-items:center;justify-content:center;height:100%;color:var(--msh-text-dim,#8b949e);text-align:center;padding:20px;">${text}</div>`;
    }
}


/*
 * APRS symbol renderer for Stations Map
 *
 * s.symbol contains APRS table + symbol code, for example:
 *   "/>"  Primary table
 *   "\\>" Alternate table
 *   "L&"  Alternate table with overlay
 *
 * Sprite layout:
 *   aprs-symbols-24-0.png = Primary table
 *   aprs-symbols-24-1.png = Alternate table
 *   aprs-symbols-24-2.png = Overlay characters
 */

function getAprsSymbolIcon(symbol, callsign = "") {

    if (!symbol || String(symbol).length < 2) {
        return null;
    }

    const value = String(symbol);

    let table = value.charAt(0);
    let code  = value.charAt(1);
    let overlay = null;

    /*
     * Standard APRS:
     * "/"  = Primary
     * "\\" = Alternate
     *
     * A-Z / 0-9 / a-j in table position are overlays
     * for the Alternate table.
     */
    if (
        table !== "/" &&
        table !== "\\"
    ) {
        overlay = table;
        table = "\\";
    }

    const ascii = code.charCodeAt(0);

    /*
     * APRS printable symbol codes are ASCII 33..126.
     */
    if (
        ascii < 33 ||
        ascii > 126
    ) {
        return null;
    }

    const index = ascii - 33;

    /*
     * Sprite sheet contains 16 columns x 6 rows.
     * Each cell occupies 24x24 CSS px; the
     * "background-size" below tells the browser to scale the sheet back
     * down to its original 24px-per-cell layout, so all position math
     * stays in 24px units regardless of source resolution.
     */
    const columns = 16;
    const sheetSize = "384px 144px"; // 16*24 x 6*24, same for all 3 sheets

    const col = index % columns;
    const row = Math.floor(index / columns);

    const sprite =
        table === "/"
            ? "/aprs-symbols-24-0.png"
            : "/aprs-symbols-24-1.png";

    const x = -(col * 24);
    const y = -(row * 24);

    let overlayHtml = "";

    if (overlay) {

        let displayOverlay = overlay;

        /*
         * APRS compressed numeric overlay:
         * a-j -> 0-9
         */
        if (
            overlay >= "a" &&
            overlay <= "j"
        ) {
            displayOverlay =
                String(
                    overlay.charCodeAt(0) -
                    "a".charCodeAt(0)
                );
        }

        /*
         * The overlay sprite sheet does NOT follow the ascii-33 layout used
         * by the primary/alternate tables above; it has its own grid:
         * "0" at row 0 col 15, "1".."9" at row 1 col 0-8, "A".."P" at row 2,
         * "Q".."Z" at row 3 col 0-9. Verified by hand against the PNG.
         */
        let overlayCol = null;
        let overlayRow = null;

        if (displayOverlay === "0") {
            overlayCol = 15;
            overlayRow = 0;
        } else if (displayOverlay >= "1" && displayOverlay <= "9") {
            overlayCol = displayOverlay.charCodeAt(0) - "1".charCodeAt(0);
            overlayRow = 1;
        } else if (displayOverlay >= "A" && displayOverlay <= "P") {
            overlayCol = displayOverlay.charCodeAt(0) - "A".charCodeAt(0);
            overlayRow = 2;
        } else if (displayOverlay >= "Q" && displayOverlay <= "Z") {
            overlayCol = displayOverlay.charCodeAt(0) - "Q".charCodeAt(0);
            overlayRow = 3;
        }

        if (overlayCol !== null) {
            const ox = -(overlayCol * 24);
            const oy = -(overlayRow * 24);

            overlayHtml = `
                <span style="
                    position:absolute;
                    left:0;
                    top:0;
                    width:24px;
                    height:24px;
                    background-image:url('/aprs-symbols-24-2.png');
                    background-repeat:no-repeat;
                    background-position:${ox}px ${oy}px;
                    background-size:${sheetSize};
                    pointer-events:none;
                "></span>
            `;
        }
    }

    return L.divIcon({
        className: "",
        html: `
            <div style="
                position:relative;
                width:24px;
                height:24px;
                background-image:url('${sprite}');
                background-repeat:no-repeat;
                background-position:${x}px ${y}px;
                background-size:${sheetSize};
            ">
                ${overlayHtml}

                <span style="
                    position:absolute;
                    left:27px;
                    top:6px;
                    font:600 10px Arial,sans-serif;
                    line-height:12px;
                    white-space:nowrap;
                    color:#111;
                    text-shadow:
                        -1px -1px 0 #fff,
                         1px -1px 0 #fff,
                        -1px  1px 0 #fff,
                         1px  1px 0 #fff;
                    pointer-events:none;
                ">${escapeHtml(callsign)}</span>
            </div>
        `,
        iconSize: [24, 24],
        iconAnchor: [12, 12],
        popupAnchor: [0, -12]
    });
}


let mapStationsCache = [];
let mapRouteLayer = null;

function getUsedDigipeaters(path) {
    if (!path) return [];

    return path
        .split(",")
        .map((x) => x.trim())
        .filter((x) => x.endsWith("*"))
        .map((x) => x.replace(/\*+$/, ""))
        .filter((x) =>
            x &&
            !x.startsWith("WIDE") &&
            !x.startsWith("TRACE") &&
            !x.startsWith("TCPIP") &&
            !x.startsWith("TCPXX") &&
            !x.startsWith("qA")
        );
}


function describeMapPath(station) {
    const digis = getUsedDigipeaters(station.path);

    // heardDirect viene del firmware: true si ALGUNA VEZ se oyo directo,
    // aunque el ultimo paquete haya llegado repetido.
    if (station.heardDirect && digis.length) {
        return "Direct+Via: " + digis.join(" → ");
    }

    if (digis.length) {
        return "Via: " + digis.join(" → ");
    }

    return "Direct";
}


function clearMapRoute() {
    if (mapRouteLayer && mapInstance) {
        mapInstance.removeLayer(mapRouteLayer);
    }
    mapRouteLayer = null;
}


function drawStationRoute(station) {
    if (!mapInstance || !iGateLatLng) return;

    clearMapRoute();

    const points = [
        L.latLng(station.lat, station.lon)
    ];

    const digis = getUsedDigipeaters(station.path);

    digis.forEach((digiCall) => {
        const digi = mapStationsCache.find((s) =>
            String(s.callsign || "").toUpperCase() === digiCall.toUpperCase()
        );

        if (digi && !(digi.lat === 0 && digi.lon === 0)) {
            points.push(L.latLng(digi.lat, digi.lon));
        }
    });

    points.push(iGateLatLng);

    const routeColor = digis.length > 0 ? "#2e7d32" : "#1565c0";

    mapRouteLayer = L.polyline(points, {
        color: routeColor,
        weight: 3,
        opacity: 0.9
    }).addTo(mapInstance);
}


function loadMapStations(stations) {
    if (!mapMarkers) return;

    mapStationsCache = stations || [];

    mapMarkers.clearLayers();
    clearMapRoute();

    let drawn = 0;
    (stations || []).forEach((s) => {
        if (s.lat === 0 && s.lon === 0) return;     // descartar estaciones sin fix

        const popup = `<b>${escapeHtml(s.callsign)}</b>`
            + (s.lastHeard ? `<br>Last: ${escapeHtml(s.lastHeard)}` : "")
            + `<br>RSSI ${s.RSSI} / SNR ${s.SNR}`
            + `<br>Packets: ${s.count}`
            + `<br><b>${escapeHtml(describeMapPath(s))}</b>`
            + (s.path ? `<br><small>Path: ${escapeHtml(s.path)}</small>` : "");

        const aprsIcon =
            getAprsSymbolIcon(s.symbol, s.callsign);

        if (aprsIcon) {

            const marker = L.marker(
                [s.lat, s.lon],
                {
                    icon: aprsIcon
                }
            )
            .bindPopup(popup)
            .addTo(mapMarkers);

            marker.on("mouseover", function () {
                drawStationRoute(s);
            });

            marker.on("mouseout", function () {
                clearMapRoute();
            });

        } else {    // Fallback: station with missing or invalid APRS symbol
            const marker = L.circleMarker([s.lat, s.lon], {
                radius: 6,
                color: "#1d6fe0",
                weight: 2,
                fillColor: "#3b8cff",
                fillOpacity: 0.9
            })
            .bindPopup(popup)
            .addTo(mapMarkers);

            marker.on("mouseover", function () {
                drawStationRoute(s);
            });

            marker.on("mouseout", function () {
                clearMapRoute();
            });
        }

        drawn++;
    });

    if (!mapAutoFitDone && drawn > 0) {             // auto-fit la 1ª vez que hay estaciones tras abrir
        fitMapToStations();
        mapAutoFitDone = true;
    }
}

// Encuadra el mapa para que entren todas las estaciones (+ el iGate). 100% navegador.
function fitMapToStations() {
    if (!mapInstance) return false;

    const pts = [];
    if (mapMarkers) {
        mapMarkers.eachLayer((layer) => {
            if (layer.getLatLng) pts.push(layer.getLatLng());
        });
    }
    if (iGateLatLng) pts.push(iGateLatLng);

    if (!pts.length) return false;
    mapInstance.fitBounds(L.latLngBounds(pts), { padding: [30, 30], maxZoom: 14 });
    return true;
}

function fetchMapStations() {
    fetch("/stations.json")
    .then((response) => response.json())
    .then((stations) => {
        loadMapStations(stations);
    })
    .catch((err) => {
        console.error(err);

        console.error(`Failed to load stations`);
    });
}

window.showMap = function () {
    if (typeof L === "undefined") {                 // sin internet el CDN de Leaflet no cargó
        setMapMessage("Map unavailable &mdash; no internet connection.<br>The map needs internet to load (OpenStreetMap).");
        return;
    }

    mapAutoFitDone = false;                          // re-encuadrar en cada apertura del Map

    if (!mapInstance) {
        mapInstance = L.map("map");

        const tiles = L.tileLayer("https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png", {
            maxZoom: 19,
            attribution: "&copy; OpenStreetMap"
        }).addTo(mapInstance);

        tiles.on("tileerror", function () {         // tiles no cargan (sin salida a internet)
            if (!mapTileErrShown) {
                mapTileErrShown = true;
                if (window.showToast) showToast("Map tiles could not load — check internet connection.");
            }
        });

        mapMarkers = L.layerGroup().addTo(mapInstance);

        const FitControl = L.Control.extend({       // botón "Fit All Stations" (control nativo de Leaflet)
            options: { position: "topright" },
            onAdd: function () {
                const btn = L.DomUtil.create("button", "");
                btn.type = "button";
                btn.title = "Fit all stations";
                btn.textContent = "Fit All Stations";
                btn.style.cssText = "background:#fff;color:#333;border:2px solid rgba(0,0,0,.2);border-radius:4px;padding:5px 9px;cursor:pointer;font:600 12px sans-serif;box-shadow:0 1px 4px rgba(0,0,0,.3);";
                L.DomEvent.on(btn, "click", (e) => {
                    L.DomEvent.stop(e);
                    fitMapToStations();
                });
                return btn;
            }
        });
        mapInstance.addControl(new FitControl());

        fetch("/configuration.json")                // centrar y marcar el iGate
        .then((response) => response.json())
        .then((config) => {
            const lat = (config.beacon && config.beacon.latitude)  || 0;
            const lon = (config.beacon && config.beacon.longitude) || 0;
            const callsign = config.callsign || "iGate";
            mapInstance.setView([lat, lon], (lat || lon) ? 12 : 2);

            if (lat || lon) {                       // símbolo APRS configurado del iGate (con su indicativo al costado)
                iGateLatLng = L.latLng(lat, lon);   // guardar para incluirlo en el auto-fit
                const iGateSymbol = ((config.beacon && config.beacon.overlay) || "") +
                                    ((config.beacon && config.beacon.symbol)  || "");
                const iGateIcon = getAprsSymbolIcon(iGateSymbol, callsign) || L.divIcon({   // respaldo: rombo rojo si el símbolo no es válido
                    className: "igate-marker",
                    html: '<div style="width:14px;height:14px;background:#e23b3b;border:2px solid #fff;transform:rotate(45deg);box-shadow:0 0 4px rgba(0,0,0,.6);"></div>',
                    iconSize: [18, 18],
                    iconAnchor: [9, 9]
                });
                L.marker([lat, lon], { icon: iGateIcon, zIndexOffset: 1000 })   // por encima de las demás estaciones
                    .bindPopup(`<b>${escapeHtml(callsign)}</b><br>This station`)
                    .addTo(mapInstance);        // directo al mapa: no se borra en los refrescos
            }
        })
        .catch(() => {
            mapInstance.setView([0, 0], 2);
        });
    }

    setTimeout(function () {                         // el div estuvo oculto: recalcular tamaño
        if (mapInstance) mapInstance.invalidateSize();
    }, 0);

    fetchMapStations();

    if (mapTimer) clearInterval(mapTimer);

    mapTimer = setInterval(function () {            // refrescar solo si la sección está visible
        const section = document.getElementById("sec-maps");
        if (section && section.classList.contains("active")) {
            fetchMapStations();
        }
    }, 15000);
}


/* --------------------------------------------------------------- wired (RP2350) build
 * The RP2350 + WIZnet W5500 port serves this same page, but that board has no
 * WiFi, no display and no ElegantOTA page, and it adds a wired IP configuration,
 * an APRS "Messages" view and its own OTA uploader. All of it is feature-detected
 * from the configuration ("network" only exists on the wired build), so on ESP32
 * boards nothing below changes the UI.
 */
function isWiredBuild(settings) {
    return !!(settings && settings.network);
}

function markUnavailable(id, note) {
    const el = document.getElementById(id);
    if (!el) return;
    el.disabled = true;
    el.title = note || "Not available on this board";
}

// Replace the description of the settings block a control belongs to.
function describeSection(id, html) {
    const el = document.getElementById(id);
    if (!el) return;
    const row = el.closest(".row.my-5") || el.closest(".row");
    if (!row) return;
    const small = row.querySelector("small");
    if (small && !small.dataset.wiredNote) {
        small.innerHTML = html;
        small.dataset.wiredNote = "1";
    }
}

function applyWiredBuildUi(settings) {
    if (!isWiredBuild(settings)) return;

    // --- wired IP configuration (DHCP or static), shown only on this build
    const net = settings.network;
    document.getElementById("network.dhcp").checked    = net.dhcp;
    document.getElementById("network.ip").value        = net.ip || "";
    document.getElementById("network.gateway").value   = net.gateway || "";
    document.getElementById("network.subnet").value    = net.subnet || "255.255.255.0";
    document.getElementById("network.dns").value       = net.dns || "";
    document.getElementById("ip-config-section").classList.remove("d-none");    // d-flex would override an inline display:none (!important), so the row hides with d-none
    document.getElementById("ip-config-hr").style.display      = "";
    document.getElementById("static-ip-config").style.display  = net.dhcp ? "none" : "";

    // --- sidebar: this build has its own Messages + OTA views, and no ElegantOTA;
    //     the footer credits the port
    document.querySelectorAll(".rp2350-only").forEach(function (el) {
        el.style.display = "";
    });
    const elegantOta = document.querySelector(".side-link.side-ota");
    if (elegantOta) elegantOta.style.display = "none";

    // --- APRS-IS -> RF gating is not ported: this build is a receive-only iGate (qAO).
    //     Kept disabled when "Enable APRS-IS connection" is toggled, too.
    const disableGateToRf = function () {
        ["aprs_is.messagesToRF", "aprs_is.objectsToRF"].forEach(function (id) {
            const el = document.getElementById(id);
            if (el) el.checked = false;
            markUnavailable(id, "Not available on this board: it only gates RF to APRS-IS");
        });
    };
    disableGateToRf();
    document.getElementById("aprs_is.active").addEventListener("change", disableGateToRf);
    describeSection("aprs_is.active",
        "Enter your APRS-IS server and credentials.<br><br>This board only gates RF &rarr; APRS-IS "
        + "(receive-only iGate): <b>Gate APRS-IS Messages / Objects to RF</b> are not available.");

    // --- WiFi: not present on this board
    ["wifi.autoAP.enabled", "wifi.autoAP.password", "wifi.autoAP.timeout"].forEach(function (id) {
        markUnavailable(id, "This board connects over Ethernet, it has no WiFi");
    });
    const addAp = document.querySelector('[data-bs-target="#add-ap"]');
    if (addAp) addAp.disabled = true;
    describeSection("wifi.autoAP.enabled", "<b>Not available</b> &mdash; this board connects via Ethernet (W5500), it has no WiFi.");

    // --- Display: headless iGate
    ["display.alwaysOn", "display.turn180", "display.timeout"].forEach(function (id) {
        markUnavailable(id, "Headless build, no display");
    });
    describeSection("display.alwaysOn", "<b>Not available</b> &mdash; this is a headless iGate (no display).");

    // --- Battery: only the internal (VSYS) reading exists here
    ["battery.monitorInternalVoltage", "battery.internalSleepVoltage", "battery.sendExternalVoltage",
     "battery.useExternalI2CSensor", "battery.monitorExternalVoltage", "battery.externalSleepVoltage",
     "battery.externalVoltagePin", "battery.voltageDividerR1", "battery.voltageDividerR2"].forEach(function (id) {
        markUnavailable(id, "Needs hardware this iGate does not have");
    });
    describeSection("battery.sendInternalVoltage",
        "Supply-voltage (VSYS) monitor.<br><br>Only <b>Send Internal Voltage</b> (adds <code>Batt=</code> to the beacon) "
        + "and <b>Send Voltage As Telemetry</b> are available &mdash; the external-voltage / health-sleep options need "
        + "hardware this iGate does not have and are disabled.");
}

const dhcpCheckbox = document.getElementById("network.dhcp");
if (dhcpCheckbox) {
    dhcpCheckbox.addEventListener("change", function () {
        document.getElementById("static-ip-config").style.display = this.checked ? "none" : "";
    });
}

/* ------------------------------------------------------------------- Messages view */
let receivedMessagesTimer = null;

function loadReceivedMessages() {
    fetch("/messages.json")
        .then((r) => r.json())
        .then((msgs) => {
            const tbody = document.getElementById("received-messages");
            if (!tbody) return;
            if (!msgs.length) {
                tbody.innerHTML = '<tr><td colspan="4" class="text-muted">No messages received yet.</td></tr>';
                return;
            }
            tbody.innerHTML = msgs.map((m) => {
                const ago = m.age < 60 ? m.age + "s" : Math.floor(m.age / 60) + "m";
                const esc = (t) => t.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
                return "<tr><td>" + ago + "</td><td>" + esc(m.from) + "</td><td>" + esc(m.via || "") + "</td><td>" + esc(m.text) + "</td></tr>";
            }).join("");
        })
        .catch((err) => console.error("Failed to load messages", err));
}

const sendMessageButton = document.getElementById("send-message");
if (sendMessageButton) {
    sendMessageButton.addEventListener("click", function (e) {
        e.preventDefault();

        const to = document.getElementById("message.to").value.trim();
        const text = document.getElementById("message.text").value.trim();
        const viaRF = document.getElementById("message.viaRF").checked;
        const viaTCP = document.getElementById("message.viaTCP").checked;
        if (!to || !text) {
            showToast("Enter both a destination callsign and a message.");
            return;
        }
        if (!viaRF && !viaTCP) {
            showToast("Pick at least one path: RF and/or APRS-IS.");
            return;
        }

        const params = "to=" + encodeURIComponent(to) + "&text=" + encodeURIComponent(text)
            + "&rf=" + (viaRF ? "1" : "0") + "&tcp=" + (viaTCP ? "1" : "0");
        // the iGate answers with what really went out, e.g. "queued (RF); not sent: APRS-IS (not connected)"
        fetch("/action?type=send-message&" + params, { method: "POST" })
            .then((r) => r.text().then((reply) => {
                showToast("Message to <b>" + escapeHtml(to) + "</b>: " + escapeHtml(reply) + ".");
                if (r.ok) document.getElementById("message.text").value = "";
            }))
            .catch(() => showToast("Could not reach the iGate: message not sent."));
    });
}

const messagesLink = document.querySelector('.side-link[data-target="sec-messages"]');
if (messagesLink) {
    messagesLink.addEventListener("click", function () {
        loadReceivedMessages();
        if (!receivedMessagesTimer) {
            receivedMessagesTimer = setInterval(function () {      // refresh only while visible
                const section = document.getElementById("sec-messages");
                if (section && section.classList.contains("active")) loadReceivedMessages();
            }, 10000);
        }
    });
}

/* ------------------------------------------------------------ OTA (firmware update) */
let otaPrevBuild = "";

function loadOtaStatus() {
    const el = document.getElementById("ota.current");
    if (!el) return;
    fetch("/status", { cache: "no-store" })
        .then((r) => r.text())
        .then((text) => { otaPrevBuild = text.trim(); el.innerHTML = "Current firmware: <b>" + otaPrevBuild + "</b>"; })
        .catch(() => { el.textContent = "Current firmware: (could not read /status)"; });
}

// after an update: poll /status until the device is back, then confirm
function waitForReboot(prev, attempt) {
    attempt = attempt || 0;
    const status = document.getElementById("ota.status");
    const el = document.getElementById("ota.current");
    if (attempt > 25) {
        status.innerHTML = '<span class="text-warning">Device did not respond after the update &mdash; please check it manually.</span>';
        return;
    }
    const controller = new AbortController();
    const t = setTimeout(() => controller.abort(), 1500);
    fetch("/status", { cache: "no-store", signal: controller.signal })
        .then((r) => r.text())
        .then((text) => {
            clearTimeout(t);
            const now = text.trim();
            el.innerHTML = "Current firmware: <b>" + now + "</b>";
            if (now !== prev) {
                status.innerHTML = '<span class="text-success"><b>&#10003; Update complete.</b> Now running the new firmware.</span>';
            } else {
                status.innerHTML = '<span class="text-success"><b>&#10003; Device is back online</b> (firmware version unchanged).</span>';
            }
        })
        .catch(() => {
            clearTimeout(t);
            status.textContent = "Waiting for the device to reboot... (" + (attempt + 1) + ")";
            setTimeout(() => waitForReboot(prev, attempt + 1), 2000);
        });
}

const otaLink = document.querySelector('.side-link[data-target="sec-ota"]');
if (otaLink) otaLink.addEventListener("click", loadOtaStatus);

const otaUploadButton = document.getElementById("ota.upload");
if (otaUploadButton) {
    otaUploadButton.addEventListener("click", function (e) {
        e.preventDefault();

        const file = document.getElementById("ota.file").files[0];
        if (!file) { showToast("Pick a firmware.bin file first."); return; }

        const user = document.getElementById("ota.user").value.trim();
        const pass = document.getElementById("ota.pass").value;
        const wrap = document.getElementById("ota.progresswrap");
        const bar = document.getElementById("ota.progress");
        const status = document.getElementById("ota.status");

        wrap.classList.remove("d-none");
        bar.style.width = "0%"; bar.textContent = "0%";
        status.textContent = "Uploading " + file.name + " (" + file.size + " bytes)...";

        let bodySent = false;
        const xhr = new XMLHttpRequest();
        xhr.open("POST", "/update", true);
        if (user) xhr.setRequestHeader("Authorization", "Basic " + btoa(user + ":" + pass));

        xhr.upload.onprogress = function (ev) {
            if (ev.lengthComputable) {
                const pct = Math.round(ev.loaded * 100 / ev.total);
                bar.style.width = pct + "%"; bar.textContent = pct + "%";
            }
        };
        xhr.upload.onload = function () { bodySent = true; };

        xhr.onload = function () {
            if (xhr.status === 200) {
                bar.style.width = "100%"; bar.textContent = "100%";
                status.innerHTML = "Update staged &mdash; waiting for the device to reboot...";
                setTimeout(() => waitForReboot(otaPrevBuild, 0), 4000);
            } else if (xhr.status === 401) {
                status.innerHTML = '<span class="text-danger">Unauthorized &mdash; check the OTA user/password.</span>';
            } else {
                status.innerHTML = '<span class="text-danger">Update failed: ' + xhr.status + " " + xhr.responseText + "</span>";
            }
        };
        xhr.onerror = function () {
            if (bodySent) {   // socket dropped after the full upload = device rebooting
                bar.style.width = "100%"; bar.textContent = "100%";
                status.innerHTML = "Update sent &mdash; waiting for the device to reboot...";
                setTimeout(() => waitForReboot(otaPrevBuild, 0), 4000);
            } else {
                status.innerHTML = '<span class="text-danger">Upload failed (connection error before the firmware was fully sent).</span>';
            }
        };
        xhr.send(file);
    });
}


/* ------------------------------------------------- keeping the form submittable
 * A control that fails HTML5 validation blocks the whole form, and when it sits in
 * a panel that is not the visible one the browser cannot show its bubble either:
 * pressing Save then does nothing at all -- no message, no request, no clue. Two
 * guards against that: pull stored values back inside the allowed range on load,
 * and, if validation still fails, open the section holding the offending control
 * and show what is wrong.
 */
function clampOutOfRangeInputs() {
    const fixed = [];

    document.querySelectorAll("#configuration input[type=number]").forEach((el) => {
        if (el.disabled || el.value === "") return;

        const value = parseFloat(el.value);
        if (isNaN(value)) return;

        const min = el.min !== "" ? parseFloat(el.min) : null;
        const max = el.max !== "" ? parseFloat(el.max) : null;

        let clamped = value;
        if (max !== null && value > max) clamped = max;
        if (min !== null && value < min) clamped = min;

        if (clamped !== value) {
            el.value = clamped;
            fixed.push((el.name || el.id) + ": " + value + " &rarr; " + clamped);
        }
    });

    if (fixed.length) {
        showToast("Stored values outside the allowed range, adjusted:<br>" + fixed.join("<br>")
                  + "<br><small>Save to keep them.</small>");
    }
}

let invalidFieldReported = false;

form.addEventListener("invalid", function (event) {
    const el = event.target;

    if (!invalidFieldReported) {          // only the first one: the rest would pile up toasts
        invalidFieldReported = true;
        setTimeout(() => { invalidFieldReported = false; }, 500);

        const section = el.closest(".panel-section");
        if (section) {
            const link = document.querySelector('.side-link[data-target="' + section.id + '"]');
            if (link) {
                link.click();             // reuses the sidebar switcher (also shows the config view)
            } else {
                document.querySelectorAll(".panel-section").forEach((s) => s.classList.remove("active"));
                section.classList.add("active");
                document.getElementById("configuration").classList.remove("d-none");
            }
        }

        showToast("<b>" + (el.name || el.id) + "</b>: " + (el.validationMessage || "invalid value"));

        setTimeout(() => {
            el.focus();
            el.scrollIntoView({ block: "center", behavior: "smooth" });
        }, 0);
    }
}, true);
