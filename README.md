# Waveshare LCD4 Rev 4.0 EEZ Starter

A small ESP-IDF project for the **Waveshare ESP32-S3-Touch-LCD-4 Rev 4.0**
(480 x 480, ST7701, GT911, CH32V003). It uses the public Waveshare board
support package, LVGL and standard EEZ Studio. No custom EEZ extensions,
EEZ Flow, network settings or credentials are required.

## Build and edit

Run the following from the project directory in an ESP-IDF terminal:

```sh
idf.py set-target esp32s3
idf.py build
```

The generated UI is already included, so EEZ Studio is not needed to compile.
To edit it, open `LCD4_Public_Demo.eez-project` in **stock EEZ Studio 0.29.0**
and select **Build** to regenerate `main/ui`. Custom code is outside that folder.
Export and firmware build verified with EEZ Studio 0.29.0, ESP-IDF 6.1.1,
LVGL 9.6.0 and Waveshare BSP 3.0.0.
Use the revision printed on your PCB, not the shape of the LCD, to identify
the board. The wiring and expander on older revisions differ.

When upgrading an existing LVGL 9.4 build, set `CONFIG_LV_MEM_SIZE_KILOBYTES=0`
and `CONFIG_LV_ASSERT_HANDLER_INCLUDE=""` in its local `sdkconfig` to clear the
deprecated overrides. New builds use the settings in `sdkconfig.defaults`.

## What the demo does

- The touch button toggles a virtual light and briefly sounds the onboard buzzer.
  It does **not** operate a physical light or an external output.
- The bottom line shows the CH32V003 input register as two hex digits, sampled once a second while idle.
- The first screen lists the ESP-IDF and LVGL versions, render mode, RGB
  framebuffer count, CPU clock and panel pixel clock from the build.
- The red LED pulses in 500 ms up/down ramps. The LED and gauge share a 10 ms
  cooperative LVGL tick; the LED is a widget, not a physical output.
- Drag left to pull the second screen over the first, then drag right to reveal
  the first again. The moving page follows your finger and snaps on release.
  The second screen has a manual slider and an independent 0-100 circular gauge.
  The gauge advances one step every 50 ms when the page is fully open; redraws
  follow the panel's refresh rate. The slider does not switch pages when dragged.
  LVGL and RGB/DMA initialization run on core 1. The demo uses 100-line partial
  rendering, one RGB framebuffer in PSRAM and a 10 MHz panel pixel clock.
- `main/app_main.c` binds the generated EEZ button to an ordinary LVGL callback.
- `main/ch32_expander.c` wraps the input registers, output direction and level,
  backlight, and buzzer. The demo drives only onboard signals: SD chip-select
  during startup and EXIO6 for a 45 ms beep when the switch changes.
  The demo forces the OFF write and checks the pin level, even when the driver's
  cached value already says OFF. It retries failed checks and does not queue
  more beeps while a pulse or OFF recovery is in progress. This cannot turn off
  the buzzer while the expander is physically unreachable over I2C.

## Hardware test notes

- Tested on a physical LCD4 Rev 4.0 board. The switch responded to touch and
  both transitions gave a short beep. The two pages could be dragged in both
  directions, and the slider could be dragged without switching pages.
- The on-screen LED fades through a soft radial glow. The glow sits below the
  build information so it does not wash out the text. The 10 ms animation tick
  is a logic update interval, not a 100 Hz panel refresh rate.
- Keep the default 10 MHz pixel clock and partial rendering as the starting
  point. The tested direct-rendering setup showed visible corruption during
  page transitions. At 16 MHz, partial rendering looked clean but did not make
  the transition noticeably faster on the test board.

## CH32V003 and display

`DemoExpanderGet()` starts the shared I2C bus and returns the BSP's CH32V003
handle. `bsp_display_start_with_config()` uses the **same** handle to bring up
the ST7701 and GT911. Do not initialize a second I2C bus or another expander
handle on that address; the driver also holds the GPIO direction and output state.

The Rev 4.0 I2C pins are **SDA GPIO15**, **SCL GPIO7**. The CH32V003 uses the
7-bit address **`0x24`**; its Waveshare firmware defines the following protocol
(this is not the generic TCA9554 register map):

| Register | Purpose |
| --- | --- |
| `0x02` | Direction mask, 1 = output |
| `0x03` | Output level mask |
| `0x04` | Read pin levels |
| `0x05` | Inverted backlight PWM, `0xFF` = off |

Some expander pins are already wired to the board. In particular, bit 1 is
touch reset, bit 3 LCD reset, and bit 4 SD chip-select. **Do not use these as
spare outputs.** The app deselects the SD card before the BSP sends any ST7701
commands. `lcd4_panel_fix.c` prevents the BSP's EXIO3 mask from being passed
as native GPIO8, which is an RGB data pin on this board. It leaves the BSP's
actual reset pulse through the expander intact. Backlight PWM alone does not
initialize the ST7701.

References: [Waveshare Rev 4.0 resources](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4/Resources-And-Documents),
[Waveshare CH32V003 driver](https://components.espressif.com/components/waveshare/custom_io_expander_ch32v003),
[official EEZ LVGL template](https://github.com/eez-open/eez-project-templates/tree/57d0f76b3e03d13d8be9f6e95928e03356bb9ff8).
The upstream template notice is included in `LICENSE.eeztpl`.
