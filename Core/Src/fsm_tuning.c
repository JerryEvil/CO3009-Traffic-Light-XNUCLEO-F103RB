/* fsm_tuning.c - Timing adjustment state machine with R == G + A check */
#include "fsm_tuning.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"

static uint8_t wrap_inc(uint8_t val) {
    return (val >= MAX_TIME_SEC) ? MIN_TIME_SEC : (uint8_t)(val + 1u);
}

static uint8_t wrap_dec(uint8_t val) {
    return (val <= MIN_TIME_SEC) ? MAX_TIME_SEC : (uint8_t)(val - 1u);
}

static uint8_t *active_edit_ptr(void) {
    switch (g_sys.tuning_state) {
        case TUNE_RED:   return &g_sys.edit_red;
        case TUNE_GREEN: return &g_sys.edit_green;
        case TUNE_AMBER: return &g_sys.edit_amber;
        default:         return &g_sys.edit_red;
    }
}

static void update_amber_blink(void) {
    if (software_timer_is_expired(TIMER_BLINK) != 0u) {
        software_timer_set(TIMER_BLINK, 250u);
        g_sys.blink_on = (uint8_t)(!g_sys.blink_on);
        if (g_sys.blink_on != 0u) {
            traffic_set_pair(TL_AMBER, TL_AMBER);
        } else {
            traffic_set_pair(TL_OFF, TL_OFF);
        }
    }
}

void fsm_tuning_run(void) {
    /* BTN_1 (MODE) or BTN_USER cancels unsaved edits and returns safely to Automatic. */
    if (button_is_pressed(BTN_ID_MODE) != 0u || button_is_pressed(BTN_ID_USER) != 0u) {
        system_enter_automatic();
        system_show_toast("TUNE CANCELLED  ", 1200u);
        return;
    }

    update_amber_blink();

    uint8_t *target = active_edit_ptr();
    if (button_is_pressed(BTN_ID_INC) != 0u) {
        *target = wrap_inc(*target);
    }
    if (button_is_pressed(BTN_ID_DEC) != 0u) {
        *target = wrap_dec(*target);
    }

    if (button_is_pressed(BTN_ID_SET) != 0u) {
        switch (g_sys.tuning_state) {
            case TUNE_INIT:
            case TUNE_RED:
                g_sys.tuning_state = TUNE_GREEN;
                break;

            case TUNE_GREEN:
                g_sys.tuning_state = TUNE_AMBER;
                break;

            case TUNE_AMBER:
                if (global_validate_timings(g_sys.edit_red, g_sys.edit_green, g_sys.edit_amber)) {
                    g_sys.time_red   = g_sys.edit_red;
                    g_sys.time_green = g_sys.edit_green;
                    g_sys.time_amber = g_sys.edit_amber;
                    system_enter_automatic();
                    system_show_toast("SAVED! R=G+A OK ", 1500u);
                } else {
                    g_sys.tuning_state = TUNE_RED;
                    system_show_toast("ERR: R != G + A ", 2000u);
                }
                break;

            default:
                g_sys.tuning_state = TUNE_RED;
                break;
        }
    }
}
