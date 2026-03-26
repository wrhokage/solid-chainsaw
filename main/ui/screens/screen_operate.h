#ifndef SCREEN_OPERATE_H
#define SCREEN_OPERATE_H

#include "lvgl.h"
#include <stdint.h>
#include <stdbool.h>

// 1. Define the callback type for the Back button
typedef void (*operate_back_cb_t)(void);

// 2. Define the state structure with all missing members
typedef struct {
    uint16_t thickness_tenths_mm;
    uint16_t conveyor_pct;
    uint32_t slice_count;
    uint32_t batch_target;
    uint8_t pattern;
    bool running;
} operate_state_t;

// Function prototypes
void screen_operate_show(operate_back_cb_t back_fn);
void operate_set_state(const operate_state_t *s);

#endif // SCREEN_OPERATE_H