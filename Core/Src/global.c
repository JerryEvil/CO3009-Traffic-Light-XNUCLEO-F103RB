/* global.c - System state, mode transitions, and timing validation */
#include "global.h"
#include "hw_config.h"
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include <string.h>

SystemContext g_sys;

bool global_validate_timings(uint8_t red, uint8_t green, uint8_t amber) {
    if (red < MIN_TIME_SEC || red > MAX_TIME_SEC) {
        return false;
    }
    if (green < MIN_TIME_SEC || green > MAX_TIME_SEC) {
        return false;
    }
    if (amber < MIN_TIME_SEC || amber > MAX_TIME_SEC) {
        return false;
    }
    return (red == (uint8_t)(green + amber));
}

void system_clear_toast_oneshot(void) {
    g_sys.toast_active = 0u;
    g_sys.toast_task_id = NO_TASK_ID;
}

void system_show_toast(const char *msg, uint32_t duration_ms) {
    if (msg == NULL) {
        return;
    }
    if (g_sys.toast_task_id != NO_TASK_ID) {
        (void)SCH_Delete_Task(g_sys.toast_task_id);
        g_sys.toast_task_id = NO_TASK_ID;
    }
    size_t len = strlen(msg);
    for (uint8_t i = 0u; i < 16u; i++) {
        g_sys.toast_msg[i] = (i < len && msg[i] != '\0') ? msg[i] : ' ';
    }
    g_sys.toast_msg[16] = '\0';
    g_sys.toast_active = 1u;

    uint32_t ticks = (duration_ms + SCHEDULER_TICK_MS - 1u) / SCHEDULER_TICK_MS;
    if (ticks == 0u) {
        ticks = 1u;
    }
    g_sys.toast_task_id = SCH_Add_Task(system_clear_toast_oneshot, ticks, 0u);
}

void system_init_state(void) {
    memset(&g_sys, 0, sizeof(g_sys));
    g_sys.time_red   = DEFAULT_TIME_RED;
    g_sys.time_green = DEFAULT_TIME_GREEN;
    g_sys.time_amber = DEFAULT_TIME_AMBER;
    g_sys.edit_red   = g_sys.time_red;
    g_sys.edit_green = g_sys.time_green;
    g_sys.edit_amber = g_sys.time_amber;
    g_sys.toast_task_id = NO_TASK_ID;
    system_enter_automatic();
}

void system_enter_automatic(void) {
    g_sys.mode = MODE_AUTOMATIC;
    g_sys.auto_state = AUTO_RED1_GREEN2;
    g_sys.countdown_r1 = g_sys.time_red;
    g_sys.countdown_r2 = g_sys.time_green;
    g_sys.blink_on = 0u;

    software_timer_clear(TIMER_BLINK);
    software_timer_set(TIMER_AUTO, (uint32_t)g_sys.time_green * 1000u);
    software_timer_set(TIMER_1S, 1000u);
    button_clear_all_flags();

    traffic_set_pair(TL_RED, TL_GREEN);
    traffic_set_alert_led(0u);
}

void system_enter_manual(void) {
    g_sys.mode = MODE_MANUAL;
    g_sys.manual_state = MAN_ALL_RED;
    g_sys.countdown_r1 = 0u;
    g_sys.countdown_r2 = 0u;
    g_sys.blink_on = 0u;

    software_timer_clear(TIMER_AUTO);
    software_timer_clear(TIMER_1S);
    software_timer_clear(TIMER_BLINK);
    button_clear_all_flags();

    traffic_set_pair(TL_RED, TL_RED);
    traffic_set_alert_led(1u);
}

void system_enter_tuning(void) {
    g_sys.mode = MODE_TUNING;
    g_sys.tuning_state = TUNE_RED;
    g_sys.edit_red   = g_sys.time_red;
    g_sys.edit_green = g_sys.time_green;
    g_sys.edit_amber = g_sys.time_amber;
    g_sys.blink_on = 1u;

    software_timer_clear(TIMER_AUTO);
    software_timer_clear(TIMER_1S);
    software_timer_set(TIMER_BLINK, 250u);
    button_clear_all_flags();

    traffic_set_pair(TL_AMBER, TL_AMBER);
    traffic_set_alert_led(1u);
}

void fsm_system_run(void) {
    switch (g_sys.mode) {
        case MODE_AUTOMATIC:
            fsm_automatic_run();
            break;
        case MODE_MANUAL:
            fsm_manual_run();
            break;
        case MODE_TUNING:
            fsm_tuning_run();
            break;
        default:
            system_enter_automatic();
            break;
    }
}
