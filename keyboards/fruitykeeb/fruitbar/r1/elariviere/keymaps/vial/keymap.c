#include QMK_KEYBOARD_H

#ifdef OLED_ENABLE

#    define SPARK_COLS 96
#    define SPARK_PAGES 3 // Pages 1, 2, 3 (24 px high)
#    define OLED_COLS 128

static uint8_t  spark_buf[SPARK_COLS];
static uint8_t  spark_idx   = 0;
static uint16_t spark_timer = 0;

/// 32x24 Fruitykeeb outline, Vertical - 1 bit per pixel (3 pages x 32 cols = 96 bytes)
static const uint8_t PROGMEM fruitbar_logo[3 * 32] = {
    // Page 0 (rows 0..7): stem, leaf, top shoulder
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x18,
    0x14,
    0x3C,
    0x78,
    0x70,
    0x00,
    0x00,
    0x00,
    0x80,
    0xC0,
    0xC0,
    0x80,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    // Page 1 (rows 8..15): left/right walls, bum curve on left, eyes/smile on right
    0x00,
    0x00,
    0xF8,
    0x04,
    0x02,
    0x02,
    0x02,
    0x02,
    0x02,
    0x12,
    0x24,
    0x24,
    0x18,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x10,
    0x00,
    0x10,
    0x20,
    0x20,
    0x10,
    0x02,
    0x02,
    0x02,
    0x04,
    0xF8,
    0x00,
    0x00,
    0x00,
    // Page 2 (rows 16..23): lower contour + bum crease
    0x00,
    0x00,
    0x0F,
    0x10,
    0x20,
    0x40,
    0x44,
    0x48,
    0x30,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x40,
    0x20,
    0x1F,
    0x00,
    0x00,
    0x00,
};

static void render_logo(void) {
    for (uint8_t p = 0; p < SPARK_PAGES; p++) {
        uint16_t base_idx = (uint16_t)(p + 1) * 128 + SPARK_COLS; // pages 1..3, cols 96..127
        for (uint8_t x = 0; x < 32; x++) {
            oled_write_raw_byte((char)pgm_read_byte(&fruitbar_logo[p * 32 + x]), base_idx + x);
        }
    }
}

static void spark_push_sample(uint8_t wpm) {
    uint8_t capped       = wpm > 150 ? 150 : wpm;
    uint8_t level        = (uint8_t)((uint16_t)capped * (SPARK_PAGES * 8 - 1) / 150);
    spark_buf[spark_idx] = level;
    spark_idx            = (uint8_t)((spark_idx + 1) % SPARK_COLS);
}

static void render_top_hud(void) {
    uint8_t mods = get_mods() | get_oneshot_mods();
    led_t   leds = host_keyboard_led_state();
    char    line[22];

    snprintf(line, sizeof(line), "L%u %c%c%c%c %-4s WPM %3u", get_highest_layer(layer_state | default_layer_state), (mods & MOD_MASK_SHIFT) ? 'S' : '.', (mods & MOD_MASK_CTRL) ? 'C' : '.', (mods & MOD_MASK_ALT) ? 'A' : '.', (mods & MOD_MASK_GUI) ? 'G' : '.', leds.caps_lock ? "CAPS" : "", get_current_wpm());

    oled_set_cursor(0, 0);
    oled_write(line, false);
}

static void render_sparkline(void) {
    for (uint8_t p = 0; p < SPARK_PAGES; p++) {
        uint8_t  page        = (uint8_t)(p + 1); // Pages 1..3
        uint8_t  page_bottom = (uint8_t)((SPARK_PAGES - p) * 8);
        uint8_t  page_top    = (uint8_t)(page_bottom - 8);
        uint16_t base_idx    = (uint16_t)page * OLED_COLS;

        for (uint8_t x = 0; x < SPARK_COLS; x++) {
            uint8_t sample_idx = (uint8_t)((spark_idx + x) % SPARK_COLS);
            uint8_t height     = spark_buf[sample_idx];
            uint8_t mask       = 0;

            if (height > page_top) {
                uint8_t filled = (uint8_t)(height - page_top);
                mask           = (filled >= 8) ? 0xFF : (uint8_t)(0xFFu << (8 - filled));
            } else if (p == SPARK_PAGES - 1) {
                mask = 0x80;
            }

            oled_write_raw_byte((char)mask, base_idx + x);
        }
    }
}

bool oled_task_user(void) {
    static bool     logo_drawn = false;
    static uint16_t hud_timer  = 0;

    if (!logo_drawn) {
        render_logo();
        logo_drawn = true;
    }

    if (timer_elapsed(hud_timer) < 150) {
        return true;
    }
    hud_timer = timer_read();

    uint8_t wpm = 0;
#    ifdef WPM_ENABLE
    wpm = get_current_wpm();
#    endif

    if (timer_elapsed(spark_timer) >= 250) {
        spark_timer = timer_read();
        spark_push_sample(wpm);
        render_sparkline();
    }

    render_top_hud();
    return true;
}

#endif