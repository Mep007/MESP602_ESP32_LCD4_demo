#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ch32_expander.h"
#include "demo_motion.h"
#include "lcd4_panel_fix.h"
#include "ui.h"

static const char *TAG = "lcd4_demo";
enum { DISPLAY_CORE = 1 };

typedef struct {
    TaskHandle_t caller;
    lv_display_t *display;
} DemoDisplayStart;

//--------------------------------------------------------------------------------
static void DemoStartDisplay(void *arg)
{
    DemoDisplayStart *start = arg;
    const TaskHandle_t caller = start->caller;
    bsp_display_cfg_t cfg = { .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG() };
    cfg.lvgl_port_cfg.task_affinity = DISPLAY_CORE;
    start->display = bsp_display_start_with_config(&cfg);
    xTaskNotifyGive(caller);
    vTaskDelete(NULL);
}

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
static void DemoShowBuildInfo(void)
{
    char render_mode[24];
#if CONFIG_BSP_DISPLAY_LVGL_DIRECT_MODE
    lv_snprintf(render_mode, sizeof(render_mode), "Direct");
#elif CONFIG_BSP_DISPLAY_LVGL_FULL_REFRESH
    lv_snprintf(render_mode, sizeof(render_mode), "Full refresh");
#else
    lv_snprintf(render_mode, sizeof(render_mode), "Partial %d rows", CONFIG_BSP_DISPLAY_LVGL_BUF_HEIGHT);
#endif
    lv_label_set_text_fmt(objects.build_info,
                          "IDF %s | LVGL %d.%d.%d\n%s | %d RGB FB\nMCU %d MHz | PCLK %u MHz",
                          esp_get_idf_version(), lv_version_major(), lv_version_minor(), lv_version_patch(),
                          render_mode, CONFIG_BSP_LCD_RGB_BUFFER_NUMS, CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ,
                          DEMO_LCD_PCLK_HZ / 1000000U);
    ESP_LOGI(TAG, "Display info:\n%s", lv_label_get_text(objects.build_info));
}

//--------------------------------------------------------------------------------
void app_main(void)
{
    const esp_io_expander_handle_t expander = DemoExpanderGet();
    ESP_ERROR_CHECK(expander ? ESP_OK : ESP_FAIL);
    /* Rev 4.0 shares SCK/MOSI between the ST7701 command bus and microSD. */
    ESP_ERROR_CHECK(DemoExpanderSetOutputs(expander, IO_EXPANDER_PIN_NUM_4, true));
    /* RGB/DMA interrupts are allocated on the same core as LVGL. */
    DemoDisplayStart start = { .caller = xTaskGetCurrentTaskHandle() };
    ESP_ERROR_CHECK(xTaskCreatePinnedToCore(DemoStartDisplay, "lcd_init", 4096, &start, 2, NULL,
                                           DISPLAY_CORE) == pdPASS ? ESP_OK : ESP_FAIL);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    ESP_ERROR_CHECK(start.display ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(DemoExpanderBacklight(60));

    if (!bsp_display_lock(0)) {
        ESP_LOGE(TAG, "Could not lock display");
        return;
    }
    ui_init();
    DemoShowBuildInfo();
    lv_obj_add_flag(objects.light_button, LV_OBJ_FLAG_CHECKABLE | LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_SCROLL_CHAIN_HOR);
    lv_obj_add_event_cb(objects.light_button, DemoLightChanged, LV_EVENT_VALUE_CHANGED, xTaskGetCurrentTaskHandle());
    DemoMotionInit();
    bsp_display_unlock();

    const TickType_t poll_period = pdMS_TO_TICKS(1000);
    TickType_t last_poll = xTaskGetTickCount() - poll_period;
    int displayed = -2;
    bool muted = false;
    for (;;) {
        if (!muted) {
            muted = DemoExpanderMute(expander) == ESP_OK;
            if (!muted) vTaskDelay(pdMS_TO_TICKS(20));
            xTaskNotifyWait(0, UINT32_MAX, NULL, 0);
            continue;
        }

        const TickType_t now = xTaskGetTickCount();
        if (now - last_poll >= poll_period) {
            last_poll = now;
            uint8_t pins = 0;
            const int next = DemoExpanderRead(expander, &pins) == ESP_OK ? (int)pins : -1;
            if (next < 0 || (pins & BSP_BEE_EN) != 0) {
                ESP_LOGW(TAG, "Buzzer OFF not confirmed during CH32V003 poll");
                muted = false;
            }
            if (next != displayed && bsp_display_lock(50)) {
                if (next < 0) lv_label_set_text_static(objects.expander_value, "Not responding");
                else lv_label_set_text_fmt(objects.expander_value, "Inputs 0x%02X", (unsigned)next);
                bsp_display_unlock();
                displayed = next;
                ESP_LOGI(TAG, "CH32V003 inputs: %d (-1 means read failed)", next);
            }
            continue;
        }

        uint32_t light_on;
        if (xTaskNotifyWait(0, UINT32_MAX, &light_on, poll_period - (now - last_poll)) == pdTRUE) {
            const esp_err_t err = DemoExpanderBeep(expander);
            muted = err == ESP_OK;
            xTaskNotifyWait(0, UINT32_MAX, NULL, 0); /* Do not queue extra beeps. */
            if (muted) {
                ESP_LOGI(TAG, "Virtual light %s; buzzer OFF verified", light_on ? "on" : "off");
            } else {
                ESP_LOGW(TAG, "Virtual light %s; buzzer error: %s; retrying OFF",
                         light_on ? "on" : "off", esp_err_to_name(err));
            }
        }
    }
}
