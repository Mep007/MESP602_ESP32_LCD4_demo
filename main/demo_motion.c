#include "demo_motion.h"
#include "esp_log.h"
#include "ui.h"

enum { GAUGE_STEP_MS = 25, GAUGE_VALUES = 101, CURTAIN_SETTLE_MS = 140 };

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
static void DemoGaugeTick(lv_timer_t *timer)
{
    (void)timer;
    const int value = (int)((lv_tick_elaps(gauge_start) / GAUGE_STEP_MS) % GAUGE_VALUES);
    if (lv_arc_get_value(objects.gauge_arc) == value) return;

    lv_arc_set_value(objects.gauge_arc, value);
    lv_label_set_text_fmt(objects.gauge_value, "%d%%", value);
}

//--------------------------------------------------------------------------------
static void DemoPagerScroll(lv_event_t *event)
{
    lv_obj_t *pager = lv_event_get_current_target(event);
    lv_timer_t *timer = lv_event_get_user_data(event);
    const bool visible = lv_obj_get_scroll_x(pager) == lv_obj_get_content_width(pager);
    if (!timer || gauge_visible == visible) return;

    gauge_visible = visible;
    if (visible) {
        gauge_start = lv_tick_get();
        DemoGaugeTick(timer);
        lv_timer_reset(timer);
        lv_timer_resume(timer);
    } else {
        lv_timer_pause(timer);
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

    lv_timer_t *timer = lv_timer_create(DemoGaugeTick, GAUGE_STEP_MS, NULL);
    if (timer) lv_timer_pause(timer);
    lv_obj_add_event_cb(pager, DemoPagerScrollBegin, LV_EVENT_SCROLL_BEGIN, NULL);
    lv_obj_add_event_cb(pager, DemoPagerScroll, LV_EVENT_SCROLL, timer);
    lv_obj_add_event_cb(pager, DemoPagerSettled, LV_EVENT_SCROLL_END, NULL);
}
