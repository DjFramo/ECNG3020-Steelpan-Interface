/*
 * B01 board_alive - Level 0 test H-T01/H-T02 (Verification and Test Plan)
 *
 * Proves the XIAO ESP32-C3, its flash size, the console on USB, both buttons,
 * the status LED and the latency marker pin, before anything else is wired.
 *
 * Pass if:
 *   - the log shows "flash 4 MB" and "console: USB Serial/JTAG";
 *   - the LED blinks at 1 Hz and the marker pin toggles at 1 Hz (scope or LED);
 *   - pressing BTN_A (or the BOOT button) and BTN_B each log one "pressed"
 *     and one "released" line per press, with no extra lines (no bounce).
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "sdkconfig.h"
#include "hub_board.h"

static const char *TAG = "b01";

#define POLL_MS      10   /* button sample period */
#define STABLE_COUNT 3    /* 3 equal samples = 30 ms debounce (HF6) */

typedef struct {
    const char *name;
    bool (*read)(void);
    bool stable;
    int  same;
} button_t;

static void button_poll(button_t *b)
{
    bool now = b->read();
    if (now == b->stable) {
        b->same = 0;
        return;
    }
    if (++b->same >= STABLE_COUNT) {
        b->stable = now;
        b->same = 0;
        ESP_LOGI(TAG, "%s %s", b->name, now ? "pressed" : "released");
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(hub_board_init());

    esp_chip_info_t chip;
    esp_chip_info(&chip);
    uint32_t flash_bytes = 0;
    esp_flash_get_size(NULL, &flash_bytes);
    ESP_LOGI(TAG, "chip rev v%d.%d, %d core(s)", chip.revision / 100, chip.revision % 100, chip.cores);
    ESP_LOGI(TAG, "flash %lu MB", (unsigned long)(flash_bytes / (1024 * 1024)));
    ESP_LOGI(TAG, "tick rate %d Hz", configTICK_RATE_HZ);
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    ESP_LOGI(TAG, "console: USB Serial/JTAG (GPIO20/21 free)");
#else
    ESP_LOGW(TAG, "console: UART0 - GPIO20/21 are NOT free; check sdkconfig.defaults");
#endif

    button_t a = { "BTN_A", hub_button_a_down, false, 0 };
    button_t b = { "BTN_B", hub_button_b_down, false, 0 };
    a.stable = a.read();
    b.stable = b.read();
    if (a.stable || b.stable) {
        ESP_LOGW(TAG, "a button reads pressed at start-up: check wiring and pull-ups");
    }

    TickType_t last = xTaskGetTickCount();
    int ticks = 0;
    bool on = false;
    while (1) {
        button_poll(&a);
        button_poll(&b);
        if (++ticks >= 500 / POLL_MS) {    /* toggle every 500 ms = 1 Hz */
            ticks = 0;
            on = !on;
            hub_led_set(on);
            hub_marker_set(on);
        }
        vTaskDelayUntil(&last, pdMS_TO_TICKS(POLL_MS));
    }
}
