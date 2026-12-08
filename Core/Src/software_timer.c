/* software_timer.c - Multi-channel software timer */
#include "software_timer.h"
#include "hw_config.h"

static uint32_t s_counter[SW_TIMER_COUNT];
static uint8_t  s_flag[SW_TIMER_COUNT];

void software_timer_init(void) {
    for (uint8_t i = 0u; i < SW_TIMER_COUNT; i++) {
        s_counter[i] = 0u;
        s_flag[i] = 0u;
    }
}

void software_timer_set(uint8_t idx, uint32_t duration_ms) {
    if (idx >= SW_TIMER_COUNT) {
        return;
    }
    s_flag[idx] = 0u;
    if (duration_ms == 0u) {
        s_counter[idx] = 0u;
        s_flag[idx] = 1u;
        return;
    }
    s_counter[idx] = (duration_ms + SCHEDULER_TICK_MS - 1u) / SCHEDULER_TICK_MS;
}

void software_timer_clear(uint8_t idx) {
    if (idx >= SW_TIMER_COUNT) {
        return;
    }
    s_counter[idx] = 0u;
    s_flag[idx] = 0u;
}

uint8_t software_timer_is_expired(uint8_t idx) {
    if (idx >= SW_TIMER_COUNT) {
        return 0u;
    }
    if (s_flag[idx] != 0u) {
        s_flag[idx] = 0u;
        return 1u;
    }
    return 0u;
}

uint8_t software_timer_peek(uint8_t idx) {
    if (idx >= SW_TIMER_COUNT) {
        return 0u;
    }
    return s_flag[idx];
}

uint32_t software_timer_remaining_ms(uint8_t idx) {
    if (idx >= SW_TIMER_COUNT) {
        return 0u;
    }
    return s_counter[idx] * SCHEDULER_TICK_MS;
}

void software_timer_run(void) {
    for (uint8_t i = 0u; i < SW_TIMER_COUNT; i++) {
        if (s_counter[i] > 0u) {
            s_counter[i]--;
            if (s_counter[i] == 0u) {
                s_flag[i] = 1u;
            }
        }
    }
}
