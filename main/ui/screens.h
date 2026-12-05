#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_MAIN = 1,
    SCREEN_ID_CONTROLS = 2,
    _SCREEN_ID_LAST = 2
};

typedef struct _objects_t {
    lv_obj_t *main;
    lv_obj_t *controls;
    lv_obj_t *screen_background;
    lv_obj_t *page_title;
    lv_obj_t *board_name;
    lv_obj_t *build_info;
    lv_obj_t *pulse_led;
    lv_obj_t *simulator_label;
    lv_obj_t *light_title;
    lv_obj_t *light_button;
    lv_obj_t *light_button_label;
    lv_obj_t *divider;
    lv_obj_t *expander_name;
    lv_obj_t *expander_value;
    lv_obj_t *expander_bus;
    lv_obj_t *main_index;
    lv_obj_t *controls_background;
    lv_obj_t *controls_title;
    lv_obj_t *gauge_arc;
    lv_obj_t *gauge_value;
    lv_obj_t *gauge_caption;
    lv_obj_t *slider_title;
    lv_obj_t *slider_value;
    lv_obj_t *demo_slider;
    lv_obj_t *controls_divider;
    lv_obj_t *controls_index;
} objects_t;

extern objects_t objects;

void create_screen_main();
void tick_screen_main();

void create_screen_controls();
void tick_screen_controls();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/