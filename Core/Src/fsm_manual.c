/* fsm_manual.c - Manual mode traffic light state machine */
#include "fsm_manual.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"

void fsm_manual_run(void) {
    if (button_is_pressed(BTN_ID_MODE) != 0u) {
        system_enter_tuning();
        return;
    }
    if (button_is_pressed(BTN_ID_USER) != 0u) {
        system_enter_automatic();
        return;
    }
    if (button_is_pressed(BTN_ID_SET) != 0u) {
        g_sys.manual_state = MAN_ALL_RED;
        software_timer_clear(TIMER_BLINK);
        traffic_set_pair(TL_RED, TL_RED);
        return;
    }
    if (button_is_pressed(BTN_ID_DEC) != 0u) {
        if (g_sys.manual_state == MAN_ALL_AMBER_BLINK) {
            g_sys.manual_state = MAN_ALL_RED;
            software_timer_clear(TIMER_BLINK);
            traffic_set_pair(TL_RED, TL_RED);
        } else {
            g_sys.manual_state = MAN_ALL_AMBER_BLINK;
            g_sys.blink_on = 1u;
            software_timer_set(TIMER_BLINK, 250u);
            traffic_set_pair(TL_AMBER, TL_AMBER);
        }
        return;
    }

    uint8_t next_pressed = button_is_pressed(BTN_ID_INC);

    switch (g_sys.manual_state) {
        case MAN_INIT:
        case MAN_ALL_RED:
            traffic_set_pair(TL_RED, TL_RED);
            if (next_pressed != 0u) {
                g_sys.manual_state = MAN_RED1_GREEN2;
                traffic_set_pair(TL_RED, TL_GREEN);
            }
            break;

        case MAN_RED1_GREEN2:
            traffic_set_pair(TL_RED, TL_GREEN);
            if (next_pressed != 0u) {
                g_sys.manual_state = MAN_RED1_AMBER2;
                traffic_set_pair(TL_RED, TL_AMBER);
            }
            break;

        case MAN_RED1_AMBER2:
            traffic_set_pair(TL_RED, TL_AMBER);
            if (next_pressed != 0u) {
                g_sys.manual_state = MAN_GREEN1_RED2;
                traffic_set_pair(TL_GREEN, TL_RED);
            }
            break;

        case MAN_GREEN1_RED2:
            traffic_set_pair(TL_GREEN, TL_RED);
            if (next_pressed != 0u) {
                g_sys.manual_state = MAN_AMBER1_RED2;
                traffic_set_pair(TL_AMBER, TL_RED);
            }
            break;

        case MAN_AMBER1_RED2:
            traffic_set_pair(TL_AMBER, TL_RED);
            if (next_pressed != 0u) {
                g_sys.manual_state = MAN_RED1_GREEN2;
                traffic_set_pair(TL_RED, TL_GREEN);
            }
            break;

        case MAN_ALL_AMBER_BLINK:
            if (software_timer_is_expired(TIMER_BLINK) != 0u) {
                software_timer_set(TIMER_BLINK, 250u);
                g_sys.blink_on = (uint8_t)(!g_sys.blink_on);
                if (g_sys.blink_on != 0u) {
                    traffic_set_pair(TL_AMBER, TL_AMBER);
                } else {
                    traffic_set_pair(TL_OFF, TL_OFF);
                }
            }
            if (next_pressed != 0u) {
                software_timer_clear(TIMER_BLINK);
                g_sys.manual_state = MAN_RED1_GREEN2;
                traffic_set_pair(TL_RED, TL_GREEN);
            }
            break;

        default:
            g_sys.manual_state = MAN_ALL_RED;
            traffic_set_pair(TL_RED, TL_RED);
            break;
    }
}
