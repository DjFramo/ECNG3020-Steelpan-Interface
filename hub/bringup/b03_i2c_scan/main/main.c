/*
 * B03 i2c_scan - Level 0 tests H-T05 (TCA9548A) and H-T06 (spoke cords)
 *
 * 1. Pulses the TCA9548A reset line.
 * 2. Scans the hub-side bus: expect exactly one device, 0x70 (the switch).
 * 3. Opens channels 0..3 one at a time and scans each: with nothing plugged in
 *    a channel shows only 0x70; with a tile (or a mock tile) plugged in it
 *    shows 0x70 plus the tile's address.
 * Repeats every 5 s so you can plug cords in and out and watch.
 *
 * Pass if: 0x70 is found every time; each channel opens (no error); an
 * unplugged channel shows no extra device; a plugged-in mock or PIC tile shows
 * its address on the right channel only.
 * Before running, check with a multimeter: 2 kOhm from SDA and SCL to 3V3 on
 * the hub side and on every channel (requirement N3).
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "hub_board.h"

static const char *TAG = "b03";

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_tca;

static int scan(const char *label)
{
    int found = 0;
    char line[160];
    int n = snprintf(line, sizeof(line), "%s:", label);
    for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
        if (i2c_master_probe(s_bus, addr, 20) == ESP_OK) {
            n += snprintf(line + n, sizeof(line) - n, " 0x%02X", addr);
            found++;
        }
    }
    ESP_LOGI(TAG, "%s%s", line, found ? "" : " (none)");
    return found;
}

static esp_err_t tca_select(uint8_t mask)
{
    return i2c_master_transmit(s_tca, &mask, 1, 20);
}

void app_main(void)
{
    ESP_ERROR_CHECK(hub_board_init());

    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = -1,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,   /* the 2 kOhm resistors do this */
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &s_bus));

    i2c_device_config_t tca_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TCA9548A_ADDR,
        .scl_speed_hz = I2C_BUS_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(s_bus, &tca_cfg, &s_tca));

    while (1) {
        hub_tca_reset();   /* after reset every channel is closed */
        int up = scan("hub side (all channels closed)");
        if (up != 1 || i2c_master_probe(s_bus, TCA9548A_ADDR, 20) != ESP_OK) {
            ESP_LOGW(TAG, "expected only 0x70 on the hub side: check TCA wiring, A0-A2 to GND, pull-ups");
        }
        for (int ch = 0; ch < SPOKE_COUNT; ch++) {
            char label[40];
            snprintf(label, sizeof(label), "spoke %d", ch);
            esp_err_t err = tca_select((uint8_t)(1u << ch));
            if (err != ESP_OK) {
                ESP_LOGE(TAG, "%s: could not open channel (%s)", label, esp_err_to_name(err));
                continue;
            }
            scan(label);
        }
        tca_select(0x00);   /* close all */
        ESP_LOGI(TAG, "---- next scan in 5 s ----");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
