/* software_timer.h - Multi-channel software timer */
#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>

#define SW_TIMER_COUNT      6u

#define TIMER_AUTO          0u  /* Phase duration in Automatic mode */
#define TIMER_1S            1u  /* 1-second countdown tick */
#define TIMER_BLINK         2u  /* 2 Hz amber blinking */
#define TIMER_TOAST         3u  /* Auxiliary / UI banner timer */
#define TIMER_MANUAL_AUX    4u  /* Manual safety / transition helper */
#define TIMER_RESERVED      5u

void     software_timer_init(void);
void     software_timer_set(uint8_t idx, uint32_t duration_ms);
void     software_timer_clear(uint8_t idx);
uint8_t  software_timer_is_expired(uint8_t idx);
uint8_t  software_timer_peek(uint8_t idx);
uint32_t software_timer_remaining_ms(uint8_t idx);
void     software_timer_run(void);  /* Scheduler task: period = 10 ms */

#endif /* SOFTWARE_TIMER_H */
