/*
 * hub_board.c - Safe start-up state for every hub pin (see hub_pins.h).
 */
#include "hub_board.h"
#include "esp_rom_sys.h"

esp_err_t hub_board_init(void)
{
    /* Outputs. Set the level before switching to output so nothing glitches. */
    gpio_set_level(PIN_AUDIO_EN, 0);          /* muted until audio is ready */
    gpio_set_level(PIN_STATUS_LED, LED_OFF_LEVEL);
    gpio_set_level(PIN_LATENCY_MARK, 0);
    gpio_set_level(PIN_TCA_RST, 1);           /* switch running */

    gpio_config_t out = {
        .pin_bit_mask = (1ULL << PIN_AUDIO_EN) | (1ULL << PIN_STATUS_LED) |
                        (1ULL << PIN_LATENCY_MARK) | (1ULL << PIN_TCA_RST),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&out);
    if (err != ESP_OK) {
        return err;
    }

    /* Buttons: inputs with the internal pull-up as well (the external 10k on
     * BTN_B and the XIAO's own pull-up on BTN_A do the real work). */
    gpio_config_t in = {
        .pin_bit_mask = (1ULL << PIN_BTN_A) | (1ULL << PIN_BTN_B),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&in);
}

bool hub_button_a_down(void) { return gpio_get_level(PIN_BTN_A) == BTN_PRESSED_LEVEL; }
bool hub_button_b_down(void) { return gpio_get_level(PIN_BTN_B) == BTN_PRESSED_LEVEL; }

void hub_led_set(bool on)       { gpio_set_level(PIN_STATUS_LED, on ? LED_ON_LEVEL : LED_OFF_LEVEL); }
void hub_audio_enable(bool on)  { gpio_set_level(PIN_AUDIO_EN, on ? 1 : 0); }
void hub_marker_set(bool high)  { gpio_set_level(PIN_LATENCY_MARK, high ? 1 : 0); }

void hub_tca_reset(void)
{
    gpio_set_level(PIN_TCA_RST, 0);
    esp_rom_delay_us(10);   /* datasheet minimum reset pulse is in nanoseconds; 10 us is ample */
    gpio_set_level(PIN_TCA_RST, 1);
    esp_rom_delay_us(10);
}
