#include "demo_motion.h"
#include "esp_log.h"
#include "ui.h"

enum {
    PT_TICK_MS = 10,
    LED_RAMP_MS = 500,
    GAUGE_STEP_MS = 50,
    GAUGE_VALUES = 101,
    CURTAIN_SETTLE_MS = 140,
};

static uint32_t led_start;
static uint16_t led_level = UINT16_MAX;
static uint32_t gauge_start;
static bool gauge_visible;
static bool controls_active;

//--------------------------------------------------------------------------------
static lv_obj_t *DemoPageLayer(lv_obj_t *pager, int32_t x)
{
    lv_obj_t *layer = lv_obj_create(pager);
    lv_obj_remove_style_all(layer);
    lv_obj_set_size(layer, lv_pct(100), lv_pct(100));
    lv_obj_set_pos(layer, x, 0);
    lv_obj_remove_flag(layer, LV_OBJ_FLAG_SCROLLABLE);
    return layer;
}

//--------------------------------------------------------------------------------
static void DemoSliderChanged(lv_event_t *event)
{
    lv_obj_t *slider = lv_event_get_current_target(event);
    lv_label_set_text_fmt(objects.slider_value, "%d%%", (int)lv_slider_get_value(slider));
}

//--------------------------------------------------------------------------------
static void DemoGaugeTick(void)
{
    const int value = (int)((lv_tick_elaps(gauge_start) / GAUGE_STEP_MS) % GAUGE_VALUES);
    if (lv_arc_get_value(objects.gauge_arc) == value) return;

    lv_arc_set_value(objects.gauge_arc, value);
    lv_label_set_text_fmt(objects.gauge_value, "%d%%", value);
}

//--------------------------------------------------------------------------------
static void DemoLedTick(void)
{
    const uint32_t cycle = 2U * LED_RAMP_MS;
    const uint32_t phase = lv_tick_elaps(led_start) % cycle;
    const uint32_t ramp = phase <= LED_RAMP_MS ? phase : cycle - phase;
    const uint8_t level = (uint8_t)(ramp * 255U / LED_RAMP_MS);
    if (led_level == level) return;

    led_level = level;
    lv_obj_set_style_bg_color(objects.pulse_led,
                              lv_color_mix(lv_color_hex(0xff4959), lv_color_hex(0x401b1f), level), 0);
    lv_obj_set_style_shadow_opa(objects.pulse_led, (lv_opa_t)(level * 110U / 255U), 0);
}

//--------------------------------------------------------------------------------
static void DemoPtOnTick(lv_timer_t *timer)
{
    (void)timer;
    /* Each activity advances once and yields back to LVGL without sleeping. */
    if (gauge_visible) DemoGaugeTick();
    else DemoLedTick();
}

//--------------------------------------------------------------------------------
static void DemoPagerScroll(lv_event_t *event)
{
    lv_obj_t *pager = lv_event_get_current_target(event);
    const bool visible = lv_obj_get_scroll_x(pager) == lv_obj_get_content_width(pager);
    if (gauge_visible == visible) return;

    gauge_visible = visible;
    if (visible) {
        gauge_start = lv_tick_get();
        DemoGaugeTick();
    }
}

//--------------------------------------------------------------------------------
static void DemoPagerScrollBegin(lv_event_t *event)
{
    lv_anim_t *snap = lv_event_get_param(event);
    if (snap) lv_anim_set_duration(snap, CURTAIN_SETTLE_MS);
}

//--------------------------------------------------------------------------------
static void DemoPagerSettled(lv_event_t *event)
{
    lv_obj_t *pager = lv_event_get_current_target(event);
    const int32_t offset = lv_obj_get_scroll_x(pager);
    const int32_t width = lv_obj_get_content_width(pager);
    if (offset != 0 && offset != width) return;

    const bool active = offset == width;
    if (controls_active == active) return;
    controls_active = active;
    ESP_LOGI("lcd4_demo", "Swipe to screen %d/2", active ? 2 : 1);
}

//--------------------------------------------------------------------------------
void DemoMotionInit(void)
{
    lv_obj_remove_flag(objects.main, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *pager = lv_obj_create(objects.main);
    lv_obj_remove_style_all(pager);
    lv_obj_set_size(pager, lv_pct(100), lv_pct(100));
    lv_obj_set_scroll_dir(pager, LV_DIR_HOR);
    lv_obj_set_scrollbar_mode(pager, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_snap_x(pager, LV_SCROLL_SNAP_START);
    lv_obj_remove_flag(pager, LV_OBJ_FLAG_SCROLL_ELASTIC);

    /* Home stays in place. A transparent snap point anchors the closed curtain. */
    lv_obj_t *home = DemoPageLayer(pager, 0);
    lv_obj_add_flag(home, LV_OBJ_FLAG_FLOATING);
    lv_obj_t *closed = DemoPageLayer(pager, 0);
    lv_obj_remove_flag(closed, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *curtain = DemoPageLayer(pager, lv_pct(100));

    /* Keep both pages editable in EEZ; move their contents into the live pager. */
    while (lv_obj_get_child_count(objects.main) > 1) {
        lv_obj_set_parent(lv_obj_get_child(objects.main, 0), home);
    }
    while (lv_obj_get_child_count(objects.controls) != 0) {
        lv_obj_set_parent(lv_obj_get_child(objects.controls, 0), curtain);
    }

    lv_obj_remove_flag(objects.demo_slider, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR);
    lv_obj_add_event_cb(objects.demo_slider, DemoSliderChanged, LV_EVENT_VALUE_CHANGED, NULL);

    led_start = lv_tick_get();
    if (!lv_timer_create(DemoPtOnTick, PT_TICK_MS, NULL)) {
        ESP_LOGE("lcd4_demo", "Could not create the demo animation timer");
    }
    lv_obj_add_event_cb(pager, DemoPagerScrollBegin, LV_EVENT_SCROLL_BEGIN, NULL);
    lv_obj_add_event_cb(pager, DemoPagerScroll, LV_EVENT_SCROLL, NULL);
    lv_obj_add_event_cb(pager, DemoPagerSettled, LV_EVENT_SCROLL_END, NULL);
}
