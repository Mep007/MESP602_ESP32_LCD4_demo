#include "ch32_expander.h"
#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

enum {
    CH32_SETTLE_MS = 4, /* At least 3 ms after a transfer with a 1 ms RTOS tick. */
    BUZZER_PULSE_MS = 45,
    BUZZER_OFF_ATTEMPTS = 3,
};

//--------------------------------------------------------------------------------
esp_io_expander_handle_t DemoExpanderGet(void)
{
    return bsp_io_expander_init();
}

//--------------------------------------------------------------------------------
esp_err_t DemoExpanderRead(esp_io_expander_handle_t expander, uint8_t *pins)
{
    if (!expander || !pins) return ESP_ERR_INVALID_ARG;

    uint32_t levels;
    vTaskDelay(pdMS_TO_TICKS(CH32_SETTLE_MS));
    const esp_err_t err = esp_io_expander_get_level(expander, UINT8_MAX, &levels);
    if (err == ESP_OK) *pins = (uint8_t)levels;
    return err;
}

//--------------------------------------------------------------------------------
esp_err_t DemoExpanderSetOutputs(esp_io_expander_handle_t expander, uint8_t mask, bool high)
{
    if (!expander || !mask) return ESP_ERR_INVALID_ARG;

    const esp_err_t err = esp_io_expander_set_dir(expander, mask, IO_EXPANDER_OUTPUT);
    return err == ESP_OK ? esp_io_expander_set_level(expander, mask, high ? 1 : 0) : err;
}

//--------------------------------------------------------------------------------
esp_err_t DemoExpanderBacklight(unsigned percent)
{
    if (percent > 100U) return ESP_ERR_INVALID_ARG;
    return bsp_display_brightness_set((int)percent);
}

//--------------------------------------------------------------------------------
esp_err_t DemoExpanderMute(esp_io_expander_handle_t expander)
{
    if (!expander) return ESP_ERR_INVALID_ARG;

    uint32_t outputs;
    const esp_err_t shadow = expander->read_output_reg(expander, &outputs);
    if (shadow != ESP_OK) return shadow;

    esp_err_t last = ESP_FAIL;
    for (unsigned attempt = 0; attempt < BUZZER_OFF_ATTEMPTS; ++attempt) {
        /* Set-level can skip an OFF write when the shadow is already low. */
        vTaskDelay(pdMS_TO_TICKS(CH32_SETTLE_MS));
        last = expander->write_output_reg(expander, outputs & ~(uint32_t)BSP_BEE_EN);
        if (last == ESP_OK) {
            uint8_t pins;
            last = DemoExpanderRead(expander, &pins);
            if (last == ESP_OK) {
                if ((pins & BSP_BEE_EN) == 0) {
                    if (attempt != 0) ESP_LOGW("lcd4_demo", "Buzzer OFF verified after %u writes", attempt + 1U);
                    return ESP_OK;
                }
                last = ESP_ERR_INVALID_STATE;
            }
        }
    }
    return last;
}

//--------------------------------------------------------------------------------
esp_err_t DemoExpanderBeep(esp_io_expander_handle_t expander)
{
    if (!expander) return ESP_ERR_INVALID_ARG;

    vTaskDelay(pdMS_TO_TICKS(CH32_SETTLE_MS));
    const esp_err_t on = esp_io_expander_set_level(expander, BSP_BEE_EN, 1);
    if (on == ESP_OK) vTaskDelay(pdMS_TO_TICKS(BUZZER_PULSE_MS - CH32_SETTLE_MS));

    const esp_err_t off = DemoExpanderMute(expander);
    return off != ESP_OK ? off : on;
}
