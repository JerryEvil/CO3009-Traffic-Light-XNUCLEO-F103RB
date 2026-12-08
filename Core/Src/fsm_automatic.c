/* fsm_automatic.c - Automatic 4-phase traffic light state machine */
#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "dht20.h"

static void update_countdown_1s(void) {
    if (software_timer_is_expired(TIMER_1S) != 0u) {
        software_timer_set(TIMER_1S, 1000u);
        if (g_sys.countdown_r1 > 1u) {
            g_sys.countdown_r1--;
        }
        if (g_sys.countdown_r2 > 1u) {
            g_sys.countdown_r2--;
        }
    }
}

void fsm_automatic_run(void) {
    if (button_is_pressed(BTN_ID_MODE) != 0u) {
        system_enter_manual();
        return;
    }
    if (button_is_pressed(BTN_ID_USER) != 0u) {
        system_enter_automatic();
        return;
    }
    if (button_is_pressed(BTN_ID_INC) != 0u) {
        dht20_task_trigger();
    }

    update_countdown_1s();

    switch (g_sys.auto_state) {
        case AUTO_INIT:
            system_enter_automatic();
            break;

        case AUTO_RED1_GREEN2:
            traffic_set_pair(TL_RED, TL_GREEN);
            if (software_timer_is_expired(TIMER_AUTO) != 0u) {
                g_sys.auto_state = AUTO_RED1_AMBER2;
                g_sys.countdown_r1 = g_sys.time_amber;
                g_sys.countdown_r2 = g_sys.time_amber;
                software_timer_set(TIMER_AUTO, (uint32_t)g_sys.time_amber * 1000u);
                software_timer_set(TIMER_1S, 1000u);
                traffic_set_pair(TL_RED, TL_AMBER);
            }
            break;

        case AUTO_RED1_AMBER2:
            traffic_set_pair(TL_RED, TL_AMBER);
            if (software_timer_is_expired(TIMER_AUTO) != 0u) {
                g_sys.auto_state = AUTO_GREEN1_RED2;
                g_sys.countdown_r1 = g_sys.time_green;
                g_sys.countdown_r2 = g_sys.time_red;
                software_timer_set(TIMER_AUTO, (uint32_t)g_sys.time_green * 1000u);
                software_timer_set(TIMER_1S, 1000u);
                traffic_set_pair(TL_GREEN, TL_RED);
            }
            break;

        case AUTO_GREEN1_RED2:
            traffic_set_pair(TL_GREEN, TL_RED);
            if (software_timer_is_expired(TIMER_AUTO) != 0u) {
                g_sys.auto_state = AUTO_AMBER1_RED2;
                g_sys.countdown_r1 = g_sys.time_amber;
                g_sys.countdown_r2 = g_sys.time_amber;
                software_timer_set(TIMER_AUTO, (uint32_t)g_sys.time_amber * 1000u);
                software_timer_set(TIMER_1S, 1000u);
                traffic_set_pair(TL_AMBER, TL_RED);
            }
            break;

        case AUTO_AMBER1_RED2:
            traffic_set_pair(TL_AMBER, TL_RED);
            if (software_timer_is_expired(TIMER_AUTO) != 0u) {
                g_sys.auto_state = AUTO_RED1_GREEN2;
                g_sys.countdown_r1 = g_sys.time_red;
                g_sys.countdown_r2 = g_sys.time_green;
                software_timer_set(TIMER_AUTO, (uint32_t)g_sys.time_green * 1000u);
                software_timer_set(TIMER_1S, 1000u);
                traffic_set_pair(TL_RED, TL_GREEN);
            }
            break;

        default:
            system_enter_automatic();
            break;
    }
}
