#include "demo_motion.h"
#include "esp_log.h"
#include "ui.h"

enum { GAUGE_STEP_MS = 10, GAUGE_VALUES = 101 };

static uint32_t gauge_start;

//--------------------------------------------------------------------------------
static void DemoSwipe(lv_event_t *event)
{
    lv_indev_t *indev = lv_indev_active();
    if (!indev) return;

    const lv_obj_t *screen = lv_event_get_current_target(event);
    const lv_dir_t direction = lv_indev_get_gesture_dir(indev);
    enum ScreensEnum target;
    if (screen == objects.main && direction == LV_DIR_LEFT) target = SCREEN_ID_CONTROLS;
    else if (screen == objects.controls && direction == LV_DIR_RIGHT) target = SCREEN_ID_MAIN;
    else return;

    lv_indev_wait_release(indev);
    loadScreen(target);
    ESP_LOGI("lcd4_demo", "Swipe to screen %d/2", (int)target);
}

//--------------------------------------------------------------------------------
static void DemoSliderChanged(lv_event_t *event)
{
    lv_obj_t *slider = lv_event_get_current_target(event);
    lv_label_set_text_fmt(objects.slider_value, "%d%%", (int)lv_slider_get_value(slider));
}

//--------------------------------------------------------------------------------
static void DemoGaugeTick(lv_timer_t *timer)
{
    (void)timer;
    const int value = (int)((lv_tick_elaps(gauge_start) / GAUGE_STEP_MS) % GAUGE_VALUES);
    if (lv_arc_get_value(objects.gauge_arc) == value) return;

    lv_arc_set_value(objects.gauge_arc, value);
    lv_label_set_text_fmt(objects.gauge_value, "%d%%", value);
}

//--------------------------------------------------------------------------------
static void DemoGaugeVisibility(lv_event_t *event)
{
    lv_timer_t *timer = lv_event_get_user_data(event);
    if (lv_event_get_code(event) == LV_EVENT_SCREEN_LOADED) {
        gauge_start = lv_tick_get();
        DemoGaugeTick(timer);
        lv_timer_reset(timer);
        lv_timer_resume(timer);
    } else {
        lv_timer_pause(timer);
    }
}

//--------------------------------------------------------------------------------
void DemoMotionInit(void)
{
    lv_obj_remove_flag(objects.main, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(objects.controls, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(objects.main, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(objects.controls, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(objects.main, DemoSwipe, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(objects.controls, DemoSwipe, LV_EVENT_GESTURE, NULL);
    lv_obj_add_event_cb(objects.demo_slider, DemoSliderChanged, LV_EVENT_VALUE_CHANGED, NULL);

    lv_timer_t *timer = lv_timer_create(DemoGaugeTick, GAUGE_STEP_MS, NULL);
    if (timer) {
        lv_timer_pause(timer);
        lv_obj_add_event_cb(objects.controls, DemoGaugeVisibility, LV_EVENT_SCREEN_LOADED, timer);
        lv_obj_add_event_cb(objects.controls, DemoGaugeVisibility, LV_EVENT_SCREEN_UNLOAD_START, timer);
    }
}
