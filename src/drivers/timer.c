/**
 * @file timer.c
 * @brief Timer driver implementation
 */

#include "drivers/timer.h"
#include <avr/io.h>
#include <avr/interrupt.h>

// Millisecond counter (updated by interrupt)
static volatile uint32_t millis_counter = 0;

void timer_init(void) {
    // Configure Timer0 for 1ms interrupts
    // We'll use CTC mode with OCR0A
    
    // At 16MHz with prescaler 64:
    // Timer frequency = 16,000,000 / 64 = 250,000 Hz
    // For 1ms (1000 Hz): OCR0A = 250 - 1 = 249
    
    // Set CTC mode (Clear Timer on Compare Match)
    TCCR0A = (1 << WGM01);  // CTC mode
    
    // Set prescaler to 64 and start timer
    TCCR0B = (1 << CS01) | (1 << CS00);  // Prescaler = 64
    
    // Set compare value for 1ms
    OCR0A = 249;
    
    // Enable Timer0 Compare A interrupt
    TIMSK0 = (1 << OCIE0A);
    
    // Enable global interrupts
    sei();
}

uint32_t timer_millis(void) {
    uint32_t m;
    uint8_t oldSREG = SREG;
    
    // Disable interrupts while reading multi-byte value
    cli();
    m = millis_counter;
    SREG = oldSREG;
    
    return m;
}

// Timer0 Compare A interrupt handler (called every 1ms)
ISR(TIMER0_COMPA_vect) {
    millis_counter++;
}
