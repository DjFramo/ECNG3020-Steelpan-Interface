/*
 * hub_board.h - Small helpers shared by the hub firmware and the bring-up tests.
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "hub_pins.h"

/* Configure every hub GPIO to its safe start-up state:
 * audio muted, LED off, marker low, switch held out of reset, buttons as inputs. */
esp_err_t hub_board_init(void);

/* true while the button is held down (active low). */
bool hub_button_a_down(void);
bool hub_button_b_down(void);

void hub_led_set(bool on);
void hub_audio_enable(bool on);
void hub_marker_set(bool high);

/* Pulse the TCA9548A reset line low for at least the datasheet minimum. */
void hub_tca_reset(void);
