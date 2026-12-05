idf_component_register(
    SRCS "app_main.c" "ch32_expander.c" "demo_motion.c" "lcd4_panel_fix.c" "ui/ui.c" "ui/screens.c" "ui/images.c" "ui/styles.c"
    INCLUDE_DIRS "." "ui"
)
idf_build_set_property(LINK_OPTIONS
    "-Wl,--wrap=esp_lcd_new_panel_st7701;-Wl,--undefined=__wrap_esp_lcd_new_panel_st7701" APPEND)
