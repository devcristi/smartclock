/**
 * @file main.c
 * @brief Main application entry point
 * 
 * Clean main function - delegates all functionality to business logic modules.
 */

#include "business_logic/system_init.h"

/**
 * @brief Application entry point
 */
int main(void) {
    system_init_peripherals();
    system_init_display();
    system_init_rtc();
    system_apply_rtc_correction_once();  // Apply -1s correction only once
    system_scan_and_report_devices();
    system_main_loop();
    
    return 0;
}