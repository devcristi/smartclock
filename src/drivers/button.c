/**
 * @file button.c
 * @brief Button input driver implementation
 */

#include "drivers/button.h"
#include "drivers/timer.h"
#include <avr/io.h>
#include <util/delay.h>

// Button pin definitions (active LOW with pull-up)
#define BUTTON_NEXT_PIN     PE5  // PWM3
#define BUTTON_PREV_PIN     PE4  // PWM2
#define BUTTON_OK_PIN       PD2  // RXD1 (Digital 19)

// Debounce constants
#define DEBOUNCE_TIME_MS    50
#define BUTTON_PRESSED      0    // Active LOW
#define BUTTON_RELEASED     1

// Button state tracking
static uint8_t button_state[3] = {BUTTON_RELEASED, BUTTON_RELEASED, BUTTON_RELEASED};
static uint8_t button_last_state[3] = {BUTTON_RELEASED, BUTTON_RELEASED, BUTTON_RELEASED};
static bool button_edge_detected[3] = {false, false, false};
static uint32_t button_press_time[3] = {0, 0, 0};  // Timestamp when button was pressed

void button_init(void) {
    // Configure NEXT button (PE5) as input with pull-up
    DDRE &= ~(1 << BUTTON_NEXT_PIN);   // Input
    PORTE |= (1 << BUTTON_NEXT_PIN);   // Pull-up enabled
    
    // Configure PREV button (PE4) as input with pull-up
    DDRE &= ~(1 << BUTTON_PREV_PIN);   // Input
    PORTE |= (1 << BUTTON_PREV_PIN);   // Pull-up enabled
    
    // Configure OK button (PD2) as input with pull-up
    DDRD &= ~(1 << BUTTON_OK_PIN);     // Input
    PORTD |= (1 << BUTTON_OK_PIN);     // Pull-up enabled
}

static uint8_t read_button_raw(button_id_t button) {
    switch (button) {
        case BUTTON_NEXT:
            return (PINE & (1 << BUTTON_NEXT_PIN)) ? BUTTON_RELEASED : BUTTON_PRESSED;
        case BUTTON_PREV:
            return (PINE & (1 << BUTTON_PREV_PIN)) ? BUTTON_RELEASED : BUTTON_PRESSED;
        case BUTTON_OK:
            return (PIND & (1 << BUTTON_OK_PIN)) ? BUTTON_RELEASED : BUTTON_PRESSED;
        default:
            return BUTTON_RELEASED;
    }
}

bool button_is_pressed(button_id_t button) {
    if (button > BUTTON_OK) return false;
    return button_state[button] == BUTTON_PRESSED;
}

bool button_was_pressed(button_id_t button) {
    if (button > BUTTON_OK) return false;
    
    if (button_edge_detected[button]) {
        button_edge_detected[button] = false;  // Clear edge flag
        return true;
    }
    return false;
}

bool button_is_held(button_id_t button, uint16_t duration_ms) {
    if (button > BUTTON_OK) return false;
    
    // If button is pressed, check how long it's been held
    if (button_state[button] == BUTTON_PRESSED) {
        uint32_t current_time = timer_millis();
        uint32_t hold_duration = current_time - button_press_time[button];
        return hold_duration >= duration_ms;
    }
    
    return false;
}

void button_update(void) {
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t current_reading = read_button_raw((button_id_t)i);
        
        // Simple debounce: if state changed, wait a bit and read again
        if (current_reading != button_state[i]) {
            _delay_ms(5);  // Small delay for debounce
            current_reading = read_button_raw((button_id_t)i);
            
            if (current_reading != button_state[i]) {
                button_last_state[i] = button_state[i];
                button_state[i] = current_reading;
                
                // Detect falling edge (button press)
                if (button_last_state[i] == BUTTON_RELEASED && 
                    button_state[i] == BUTTON_PRESSED) {
                    button_edge_detected[i] = true;
                    button_press_time[i] = timer_millis();  // Record press time
                }
                
                // Reset press time on release
                if (button_state[i] == BUTTON_RELEASED) {
                    button_press_time[i] = 0;
                }
            }
        }
    }
}
