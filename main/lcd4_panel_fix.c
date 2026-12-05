#include "bsp/esp-bsp.h"
#include "esp_lcd_st7701.h"

esp_err_t __real_esp_lcd_new_panel_st7701(esp_lcd_panel_io_handle_t io,
                                       const esp_lcd_panel_dev_config_t *config,
                                       esp_lcd_panel_handle_t *out);

//--------------------------------------------------------------------------------
esp_err_t __wrap_esp_lcd_new_panel_st7701(esp_lcd_panel_io_handle_t io,
                                       const esp_lcd_panel_dev_config_t *config,
                                       esp_lcd_panel_handle_t *out)
{
    if (!config || (int)config->reset_gpio_num != (int)BSP_LCD_RST) {
        return __real_esp_lcd_new_panel_st7701(io, config, out);
    }

    /* The BSP already pulses CH32 EXIO3. Its mask is 8, not native ESP32 GPIO8. */
    esp_lcd_panel_dev_config_t corrected = *config;
    corrected.reset_gpio_num = GPIO_NUM_NC;
    return __real_esp_lcd_new_panel_st7701(io, &corrected, out);
}
