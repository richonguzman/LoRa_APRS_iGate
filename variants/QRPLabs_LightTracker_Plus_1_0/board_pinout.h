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

#ifndef BOARD_PINOUT_H_
#define BOARD_PINOUT_H_

    //  LoRa Radio
    #define HAS_SX1268
    #define HAS_1W_LORA
    #define HAS_TCXO
    #define RADIO_VCC_PIN           21
    #define RADIO_SCLK_PIN          12
    #define RADIO_MISO_PIN          13
    #define RADIO_MOSI_PIN          11
    #define RADIO_CS_PIN            10
    #define RADIO_RST_PIN           9
    #define RADIO_DIO1_PIN          5
    #define RADIO_BUSY_PIN          6
    #define RADIO_RXEN              42
    #define RADIO_TXEN              14
    #define RADIO_WAKEUP_PIN        RADIO_DIO1_PIN
    #define GPIO_WAKEUP_PIN         GPIO_SEL_5

    //  I2C
    #define USE_WIRE_WITH_OLED_PINS

    //  Display
    #define HAS_DISPLAY

    #undef  OLED_SDA
    #undef  OLED_SCL
    #undef  OLED_RST

    #define OLED_SDA                3
    #define OLED_SCL                4
    #define OLED_RST                -1      // Reset pin # (or -1 if sharing Arduino reset pin)

    //  Aditional Config
    #define INTERNAL_LED_PIN        16
    #define BATTERY_PIN             1
    #define BUTTON_PIN              0
    #define DISPLAY_WAKE_BUTTON_PIN BUTTON_PIN  // BOOT button wakes the display
    #define SOLAR_CHARGE_PIN        48      // HIGH = solar charging disabled / LOW = enabled
    #define SOLAR_CHARGE_ENABLED_STATE  LOW
    #define SOLAR_CHARGE_DISABLE_TEMP   -4.0    // °C: below this, stop charging (Li-Ion must not charge below 0°C)
    #define SOLAR_CHARGE_ENABLE_TEMP    -3.0    // °C: above this, charge again (1°C hysteresis)

    //  Onboard Sensors
    #define HAS_SHTC3                           // temperature/humidity (I2C 0x70), used for solar charge protection

    //  GPS (LightTracker Plus 1.0 - pins from lightaprs/LightLoRaAPRS variant.h)
    #define HAS_GPS
    #define GPS_BAUDRATE            9600
    #define GPS_TX                  18      // GPS module TX -> ESP32 RX
    #define GPS_RX                  17      // GPS module RX <- ESP32 TX
    #define GPS_VCC_PIN             33      // GPS power switch (PNP)
    #define GPS_VCC_ON_STATE        LOW
    #define GPS_VCC_OFF_STATE       HIGH

#endif