#include "bsp/esp-bsp.h"
#include "esp_lcd_st7701.h"
#include "lcd4_panel_fix.h"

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

    const st7701_vendor_config_t *vendor = config->vendor_config;
    if (!vendor || !vendor->rgb_config) return __real_esp_lcd_new_panel_st7701(io, &corrected, out);

    /* Leave PSRAM bandwidth for rendering while the RGB panel is scanning. */
    esp_lcd_rgb_panel_config_t rgb = *vendor->rgb_config;
    rgb.timings.pclk_hz = DEMO_LCD_PCLK_HZ;
    st7701_vendor_config_t adjusted_vendor = *vendor;
    adjusted_vendor.rgb_config = &rgb;
    corrected.vendor_config = &adjusted_vendor;
    return __real_esp_lcd_new_panel_st7701(io, &corrected, out);
}
