/**
 * @file timer.h
 * @brief Timer driver for system timing and interrupts
 */

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/**
 * @brief Initialize Timer0 for 1ms interrupts
 * 
 * Configures Timer0 in CTC mode to generate interrupts every 1ms.
 * Used for millis() counter and button timing.
 */
void timer_init(void);

/**
 * @brief Get milliseconds since system start
 * 
 * @return Milliseconds count (wraps around after ~49 days)
 */
uint32_t timer_millis(void);

#endif // TIMER_H
