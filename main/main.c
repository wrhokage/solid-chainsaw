/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 * SPDX-License-Identifier: Apache-2.0
 */

#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h" 
#include "cJSON.h"             

#include "lvgl.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "bsp_board_extra.h"

// UI Screen Headers
#include "ui/screens/screen_startup.h"
#include "ui/screens/screen_menu.h"
#include "ui/screens/screen_diagnostics.h" 
#include "ui/screens/screen_operate.h"   
#include "ui/screens/screen_service.h"

/* --- RUMBA32 COMMS HEADERS --- */
#include "rumba_uart.h"
#include "rumba_comms.h"

static const char *TAG = "A400";

/* ======== RUMBA32 INCOMING DATA PARSER ======== */

void rumba_parse_incoming_json(const char* json_str) {
    cJSON *root = cJSON_Parse(json_str);
    if (root == NULL) return;

    cJSON *cmd = cJSON_GetObjectItem(root, "cmd");
    if (cJSON_IsString(cmd)) {
        
        // 1. Handle Live Diagnostics
        if (strcmp(cmd->valuestring, "DIAG_DATA") == 0) {
            diagnostics_state_t st;
            st.carriage_rpm = (float)cJSON_GetObjectItem(root, "c_rpm")->valuedouble;
            
            cJSON *c_pwm = cJSON_GetObjectItem(root, "c_pwm");
            st.carriage_pwm = c_pwm ? c_pwm->valueint : 0;
            
            cJSON *f_rpm = cJSON_GetObjectItem(root, "f_rpm");
            st.feed_rpm = f_rpm ? (float)f_rpm->valuedouble : 0.0f;
            
            cJSON *f_pwm = cJSON_GetObjectItem(root, "f_pwm");
            st.feed_pwm = f_pwm ? f_pwm->valueint : 0;
            
            st.home_pos = cJSON_IsTrue(cJSON_GetObjectItem(root, "h_pos"));
            st.thick_home = cJSON_IsTrue(cJSON_GetObjectItem(root, "t_home"));
            st.feeder_home = cJSON_IsTrue(cJSON_GetObjectItem(root, "f_home"));
            st.blade_contactor = cJSON_IsTrue(cJSON_GetObjectItem(root, "blade"));

            bsp_display_lock(0);
            diagnostics_set_state(&st);
            bsp_display_unlock();
        }

        // 2. Handle Feed Slider Updates
        else if (strcmp(cmd->valuestring, "UPDATE_FEED") == 0) {
            cJSON *val = cJSON_GetObjectItem(root, "val");
            if (cJSON_IsNumber(val)) {
                bsp_display_lock(0);
                // operate_update_live_feed((uint16_t)val->valueint);
                bsp_display_unlock();
            }
        }
    }
    cJSON_Delete(root);
}

/* ======== UI FLOW CALLBACKS ======== */

static void menu_cb(menu_action_t action);

static void show_menu_again(void) {
    screen_menu_show(menu_cb);
}

static void service_action_cb(service_action_t action) {
    ESP_LOGI(TAG, "Service Action Triggered: %d", action);
}

static void menu_cb(menu_action_t action) {
    switch(action) {
        case MENU_DIAGNOSTICS:
            screen_diagnostics_show(show_menu_again); 
            break;
        case MENU_OPERATE:
            screen_operate_show(show_menu_again);
            break;
        case MENU_SERVICE:
            screen_service_show(service_action_cb, show_menu_again);
            break;
        default:
            screen_menu_show(menu_cb);
            break;
    }
}

static void startup_done(void) {
    screen_menu_show(menu_cb);
}

/* ======== APP MAIN ======== */

void app_main(void) {
    // 1. Initialize NVS (Required for storage)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. Load the last saved recipe from Flash Memory
    // operate_load_from_nvs();

    // 3. Hardware UART Setup
    rumba_uart_init(); 
    
    // 4. Safety Heartbeat Timer (1Hz)
    TimerHandle_t heartbeat_timer = xTimerCreate(
        "HB", 
        pdMS_TO_TICKS(1000), 
        pdTRUE, 
        (void *)0, 
        (TimerCallbackFunction_t)rumba_comms_send_heartbeat
    );
    if (heartbeat_timer) xTimerStart(heartbeat_timer, 0);

    // 5. BSP Initialization for Waveshare 7B
    bsp_display_cfg_t cfg = {
        .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG(),
        .buffer_size = BSP_LCD_DRAW_BUFF_SIZE,
        .double_buffer = BSP_LCD_DRAW_BUFF_DOUBLE,
        .flags = {.buff_dma = true, .buff_spiram = true, .sw_rotate = true}
    };

    lv_display_t *disp = bsp_display_start_with_config(&cfg);
    bsp_display_backlight_on();
    if (disp) bsp_display_rotate(disp, LV_DISPLAY_ROTATION_180);

    // 6. Launch Startup Screen
    bsp_display_lock(0);
    screen_startup_show(startup_done);
    bsp_display_unlock();

    ESP_LOGI(TAG, "System Core Online with NVS Recipe Load.");
}