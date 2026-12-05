#ifndef PUBLIC_DEMO_CH32_EXPANDER_H
#define PUBLIC_DEMO_CH32_EXPANDER_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_io_expander.h"

/* Reuse the board's CH32V003 handle; do not create a second handle for 0x24. */
esp_io_expander_handle_t DemoExpanderGet(void);
esp_err_t DemoExpanderRead(esp_io_expander_handle_t expander, uint8_t *pins);

/* Examples for an already-initialized BSP. Never use a mask for unverified pins. */
esp_err_t DemoExpanderSetOutputs(esp_io_expander_handle_t expander, uint8_t mask, bool high);
esp_err_t DemoExpanderBacklight(unsigned percent);
esp_err_t DemoExpanderMute(esp_io_expander_handle_t expander);
/* Call only when the buzzer was confirmed off; on error, retry mute first. */
esp_err_t DemoExpanderBeep(esp_io_expander_handle_t expander);

#endif
