#include "ch32_expander.h"
#include "bsp/esp-bsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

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
esp_err_t DemoExpanderBeep(esp_io_expander_handle_t expander)
{
    if (!expander) return ESP_ERR_INVALID_ARG;

    const esp_err_t on = esp_io_expander_set_level(expander, BSP_BEE_EN, 1);
    if (on == ESP_OK) vTaskDelay(pdMS_TO_TICKS(45));

    esp_err_t off = esp_io_expander_set_level(expander, BSP_BEE_EN, 0);
    if (off != ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(10));
        off = esp_io_expander_set_level(expander, BSP_BEE_EN, 0);
    }
    return off != ESP_OK ? off : on;
}
