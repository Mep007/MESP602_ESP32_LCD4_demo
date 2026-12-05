#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ch32_expander.h"
#include "ui.h"

static const char *TAG = "lcd4_demo";

//--------------------------------------------------------------------------------
static void DemoLightChanged(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_current_target(event);
    const bool on = lv_obj_has_state(button, LV_STATE_CHECKED);
    lv_label_set_text_static(objects.light_title, on ? "Light on" : "Light off");
    lv_label_set_text_static(objects.light_button_label, on ? "Turn off" : "Turn on");
    TaskHandle_t main_task = lv_event_get_user_data(event);
    xTaskNotify(main_task, on ? 1U : 0U, eSetValueWithOverwrite);
}

//--------------------------------------------------------------------------------
void app_main(void)
{
    const esp_io_expander_handle_t expander = DemoExpanderGet();
    ESP_ERROR_CHECK(expander ? ESP_OK : ESP_FAIL);
    /* Rev 4.0 shares SCK/MOSI between the ST7701 command bus and microSD. */
    ESP_ERROR_CHECK(DemoExpanderSetOutputs(expander, IO_EXPANDER_PIN_NUM_4, true));
    ESP_ERROR_CHECK(bsp_display_start() ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(DemoExpanderBacklight(60));

    if (!bsp_display_lock(0)) {
        ESP_LOGE(TAG, "Could not lock display");
        return;
    }
    ui_init();
    lv_obj_add_flag(objects.light_button, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_add_event_cb(objects.light_button, DemoLightChanged, LV_EVENT_VALUE_CHANGED, xTaskGetCurrentTaskHandle());
    bsp_display_unlock();

    int displayed = -2;
    for (;;) {
        uint8_t pins;
        const int next = DemoExpanderRead(expander, &pins) == ESP_OK ? (int)pins : -1;
        if (next != displayed && bsp_display_lock(50)) {
            if (next < 0) lv_label_set_text_static(objects.expander_value, "Not responding");
            else lv_label_set_text_fmt(objects.expander_value, "Inputs 0x%02X", (unsigned)next);
            bsp_display_unlock();
            displayed = next;
            ESP_LOGI(TAG, "CH32V003 inputs: %d (-1 means read failed)", next);
        }
        uint32_t light_on;
        if (xTaskNotifyWait(0, UINT32_MAX, &light_on, pdMS_TO_TICKS(1000)) == pdTRUE) {
            const esp_err_t err = DemoExpanderBeep(expander);
            ESP_LOGI(TAG, "Virtual light %s; buzzer: %s", light_on ? "on" : "off", esp_err_to_name(err));
        }
    }
}
