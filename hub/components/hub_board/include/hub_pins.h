/*
 * hub_pins.h - Hub pin map for the XIAO ESP32-C3 (steelpan hub)
 *
 * Single source of truth for every GPIO the hub uses. Change a pin here and
 * nowhere else. Design record: "Hub Design Definition", section 7 (16 Dec 2026).
 *
 * All 11 XIAO GPIOs are used. GPIO20/21 are free only because the console is
 * moved to the USB Serial/JTAG port (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y in
 * sdkconfig.defaults). Logs still arrive on the same USB cable.
 *
 * Strapping pins (ESP32-C3 datasheet, Table 3-3): GPIO2, GPIO8, GPIO9.
 *   GPIO9 must read 1 at reset for normal (SPI) boot -> only an active-low
 *         button with a pull-up goes here. Holding it at reset enters download
 *         mode, which is the XIAO BOOT button's normal behaviour.
 *   GPIO8 must read 1 to enter download mode -> the LED is wired from 3V3 so
 *         the pin idles high (active-low LED).
 *   GPIO2 should be pulled up at reset (glitch note in the datasheet) -> an
 *         active-low button with an external 10 kOhm pull-up.
 */
#pragma once

#include "driver/gpio.h"

/* XIAO label -> GPIO                                      Signal            */
#define PIN_BTN_B          GPIO_NUM_2   /* D0  input, active low, ext 10k pull-up (strapping) */
#define PIN_I2S_BCLK       GPIO_NUM_3   /* D1  I2S bit clock -> MAX98357A BCLK, PCM5102 BCK   */
#define PIN_I2S_WS         GPIO_NUM_4   /* D2  I2S word select -> MAX98357A LRC, PCM5102 LCK  */
#define PIN_I2S_DOUT       GPIO_NUM_5   /* D3  I2S data -> MAX98357A DIN, PCM5102 DIN         */
#define PIN_I2C_SDA        GPIO_NUM_6   /* D4  I2C data -> TCA9548A SDA (2k pull-up)          */
#define PIN_I2C_SCL        GPIO_NUM_7   /* D5  I2C clock -> TCA9548A SCL (2k pull-up)         */
#define PIN_TCA_RST        GPIO_NUM_21  /* D6  TCA9548A RESET, active low                      */
#define PIN_AUDIO_EN       GPIO_NUM_20  /* D7  high = play; MAX98357A SD + PCM5102 XSMT; 10k pull-down */
#define PIN_STATUS_LED     GPIO_NUM_8   /* D8  LED to 3V3 via 330R, active low (strapping)     */
#define PIN_BTN_A          GPIO_NUM_9   /* D9  input, active low, also the XIAO BOOT button     */
#define PIN_LATENCY_MARK   GPIO_NUM_10  /* D10 test output: high for one block at a voice start */

/* Logic levels for the active-low parts */
#define BTN_PRESSED_LEVEL  0
#define LED_ON_LEVEL       0
#define LED_OFF_LEVEL      1

/* I2C addresses (Hub Design Definition, section 6) */
#define TCA9548A_ADDR      0x70   /* A0..A2 tied to GND */
#define SPOKE_COUNT        4      /* TCA9548A channels 0..3 in use */
/* Tile addresses and the reply format: shared/protocol/tile_protocol.h */

#define I2C_BUS_HZ         100000 /* standard mode, requirement I-01 */
