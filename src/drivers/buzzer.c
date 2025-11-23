/**
 * @file buzzer.c
 * @brief Buzzer driver implementation using Timer1 PWM
 */

#include "drivers/buzzer.h"
#include "config.h"
#include <avr/io.h>
#include <util/delay.h>

void buzzer_init(void) {
    // Set PWM9 (PH6) as output
    BUZZER_DDR |= (1 << BUZZER_PIN);
    
    // Turn off buzzer initially
    buzzer_off();
}

void buzzer_on(uint16_t frequency_hz) {
    // Configure Timer1 for Fast PWM mode (mode 14: ICR1 as TOP)
    // PB5 is OC1A on Arduino Mega 2560
    // COM1A1:0 = 10 (Clear OC1A on compare match, set at BOTTOM)
    // WGM13:0 = 1110 (Fast PWM, ICR1 as TOP)
    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    
    // Set prescaler to 8
    // CS12:0 = 010 (prescaler = 8)
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS11);
    
    // Calculate ICR1 for desired frequency
    // f_PWM = F_CPU / (prescaler * (1 + ICR1))
    // ICR1 = (F_CPU / (prescaler * f_PWM)) - 1
    // For 16MHz and prescaler 8:
    // ICR1 = (16000000 / (8 * frequency_hz)) - 1
    
    uint32_t icr_value = (16000000UL / (8UL * frequency_hz)) - 1;
    if (icr_value > 65535) icr_value = 65535;  // Clamp to 16-bit max
    
    ICR1 = (uint16_t)icr_value;
    OCR1A = ICR1 / 2;  // 50% duty cycle
}

void buzzer_off(void) {
    // Disconnect OC1A (disable PWM output)
    TCCR1A &= ~((1 << COM1A1) | (1 << COM1A0));
    
    // Set pin low
    BUZZER_PORT &= ~(1 << BUZZER_PIN);
}

void buzzer_beep(uint16_t frequency_hz, uint16_t duration_ms) {
    buzzer_on(frequency_hz);
    _delay_ms(duration_ms);
    buzzer_off();
}
