#ifndef SCREEN_DIAGNOSTICS_H
#define SCREEN_DIAGNOSTICS_H

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The structure sent from Rumba32 via JSON
typedef struct {
    float carriage_rpm;
    int   carriage_pwm;
    float feed_rpm;
    int   feed_pwm;
    bool  home_pos;
    bool  thick_home;
    bool  feeder_home;
    bool  blade_contactor;
} diagnostics_state_t;

typedef void (*diag_back_cb_t)(void);

// Screen Lifecycle
void screen_diagnostics_show(diag_back_cb_t back_fn);
void diagnostics_set_state(const diagnostics_state_t *st);

// UI Update Helpers - Updated to match screen_diagnostics.c implementation
void diag_set_status(const char *txt);
void diag_set_knife(bool c);
void diag_set_safety(bool estop, bool loop, bool blade);

// rpm changed to uint16_t, pwm changed to uint8_t to match .c file
void diag_set_motor(uint8_t id, uint16_t r, uint8_t p, bool t, bool th);

#ifdef __cplusplus
}
#endif

#endif // SCREEN_DIAGNOSTICS_H