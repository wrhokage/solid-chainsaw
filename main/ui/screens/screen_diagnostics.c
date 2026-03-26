#include "screen_diagnostics.h"
#include "esp_log.h"
#include <stdio.h>

static const char *TAG = "UI_DIAG";

// UI References
static diag_back_cb_t g_back = NULL;
static lv_obj_t *lbl_diag_status;
static lv_obj_t *led_estop, *led_loop, *led_knife;

// Motor UI Components (Example structures)
typedef struct {
    lv_obj_t *bar_pwm;
    lv_obj_t *lbl_rpm;
} motor_ui_t;

static motor_ui_t motors[2]; // 0: Carriage, 1: Feed

// --- INTERNAL HELPERS ---

static void style_led(lv_obj_t *led, bool active, lv_color_t color_on, lv_color_t color_off) {
    if (!led) return;
    if (active) {
        lv_obj_set_style_bg_color(led, color_on, 0);
        lv_led_on(led);
    } else {
        lv_obj_set_style_bg_color(led, color_off, 0);
        lv_led_off(led);
    }
}

// --- CALLBACKS ---

static void back_btn_cb(lv_event_t *e) {
    if (g_back) g_back();
}

// --- UI UPDATE HELPERS (Matching Header Signatures) ---

void diag_set_status(const char *txt) {
    if (lbl_diag_status) lv_label_set_text(lbl_diag_status, txt);
}

void diag_set_knife(bool c) { 
    style_led(led_knife, c, lv_color_hex(0x9B59B6), lv_color_hex(0x2C3E50)); 
}

void diag_set_safety(bool estop, bool loop, bool blade) {
    style_led(led_estop, estop, lv_color_hex(0xE74C3C), lv_color_hex(0x2C3E50));
    style_led(led_loop,  loop,  lv_color_hex(0x2ECC71), lv_color_hex(0x2C3E50));
    diag_set_knife(blade);
}

void diag_set_motor(uint8_t id, uint16_t r, uint8_t p, bool t, bool th) {
    if (id >= 2) return;
    
    if (motors[id].bar_pwm) lv_bar_set_value(motors[id].bar_pwm, p, LV_ANIM_ON);
    
    if (motors[id].lbl_rpm) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d RPM", r);
        lv_label_set_text(motors[id].lbl_rpm, buf);
    }
}

// --- MAIN ENTRY POINT (Linker Requirement) ---

/**
 * @brief Updates the UI with fresh data from the Rumba32
 */
void diagnostics_set_state(const diagnostics_state_t *st) {
    if (!st) return;

    // 1. Update Motors (Carriage and Feed)
    diag_set_motor(0, (uint16_t)st->carriage_rpm, (uint8_t)st->carriage_pwm, true, false);
    diag_set_motor(1, (uint16_t)st->feed_rpm, (uint8_t)st->feed_pwm, true, false);

    // 2. Update Safety LEDs
    diag_set_safety(false, !st->home_pos, st->blade_contactor);

    // 3. Update Status Text based on priorities
    if (st->blade_contactor) diag_set_status("BLADE ENERGIZED");
    else if (st->home_pos) diag_set_status("CARRIAGE AT HOME");
    else diag_set_status("SYSTEM IDLE");
}

// --- SCREEN RENDERER ---

void screen_diagnostics_show(diag_back_cb_t back_fn) {
    g_back = back_fn;
    
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    // Title
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SYSTEM DIAGNOSTICS");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // Back Button
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 100, 50);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 20);
    lv_obj_add_event_cb(btn_back, back_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_label_set_text(lv_label_create(btn_back), "BACK");

    // Status Label
    lbl_diag_status = lv_label_create(scr);
    lv_obj_set_style_text_color(lbl_diag_status, lv_color_hex(0xBDC3C7), 0);
    lv_obj_align(lbl_diag_status, LV_ALIGN_BOTTOM_MID, 0, -20);
    diag_set_status("WAITING FOR DATA...");

    // (Add your Motor Bar and LED creation code here...)
    // Example LED Init:
    led_knife = lv_led_create(scr);
    lv_obj_set_size(led_knife, 30, 30);
    lv_obj_align(led_knife, LV_ALIGN_CENTER, 0, 50);
    diag_set_knife(false);
}