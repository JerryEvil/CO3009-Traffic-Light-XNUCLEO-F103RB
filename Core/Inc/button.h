/* button.h - Debounced button driver */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

typedef enum {
    BTN_ID_MODE = 0,    /* D7  (PA8)  - Switch mode */
    BTN_ID_INC  = 1,    /* D8  (PA9)  - Next manual phase / Increment (+) / Refresh DHT20 */
    BTN_ID_DEC  = 2,    /* D9  (PC7)  - Toggle amber blink / Decrement (-) */
    BTN_ID_SET  = 3,    /* D10 (PB6)  - Emergency all-red / Select & Confirm tuning */
    BTN_ID_USER = 4,    /* On-board USER button (PC13) - Quick reset to Automatic */
    BTN_COUNT   = 5
} ButtonId;

#define BUTTON_LONG_PRESS_TICKS     100u    /* 100 * 10 ms = 1000 ms */
#define BUTTON_REPEAT_TICKS         25u     /*  25 * 10 ms =  250 ms */

void    button_init(void);
void    button_reading(void);               /* Scheduler task: period = 10 ms */
uint8_t button_is_pressed(ButtonId id);     /* Read and clear short-press / repeat event */
uint8_t button_is_long_pressed(ButtonId id);/* Read and clear 1-second hold event */
uint8_t button_is_held(ButtonId id);        /* Level check (debounced) */
void    button_clear_all_flags(void);

#endif /* BUTTON_H */
