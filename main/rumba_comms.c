#include "rumba_comms.h"
#include "rumba_uart.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

// Generic helper to send a formatted string over UART
void rumba_comms_send_string(const char *fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    
    rumba_uart_send(buf);
}

// RESTORED & CORRECTED: Matches the header signature exactly
void rumba_comms_send_start_recipe(int target_slices, uint16_t thickness, float conv, float carriage, float chain, uint16_t feed_mm) {
    char tx_buffer[256];
    
    // Pack all parameters into the JSON format the Rumba32 expects
    snprintf(tx_buffer, sizeof(tx_buffer), 
             "{\"cmd\":\"start_recipe\", \"slices\":%d, \"thick\":%u, \"conv\":%.2f, \"car\":%.2f, \"chain\":%.2f, \"feed\":%u}\n", 
             target_slices, thickness, conv, carriage, chain, feed_mm);
             
    rumba_uart_send(tx_buffer);
}

void rumba_comms_send_stop(void) {
    rumba_comms_send_string("{\"cmd\":\"stop\"}\n");
}

void rumba_comms_send_heartbeat(void) {
    rumba_comms_send_string("{\"cmd\":\"ping\"}\n");
}

void rumba_comms_send_jog_motor(const char *motor, const char *dir, float speed) {
    rumba_comms_send_string("{\"cmd\":\"JOG\", \"motor\":\"%s\", \"dir\":\"%s\", \"spd\":%.2f}\n", 
                             motor, dir, speed);
}

void rumba_comms_send_feed_position(uint16_t mm) {
    rumba_comms_send_string("{\"cmd\":\"feed_pos\", \"mm\":%u}\n", mm);
}