/* global.h - Shared system state, timing rules, and mode transitions */
#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdint.h>
#include <stdbool.h>

#define DEFAULT_TIME_RED    5u
#define DEFAULT_TIME_GREEN  3u
#define DEFAULT_TIME_AMBER  2u
#define MIN_TIME_SEC        1u
#define MAX_TIME_SEC        99u

typedef enum {
    MODE_AUTOMATIC = 0,
    MODE_MANUAL    = 1,
    MODE_TUNING    = 2
} SystemMode;

typedef enum {
    AUTO_INIT = 0,
    AUTO_RED1_GREEN2,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2
} AutoState;

typedef enum {
    MAN_INIT = 0,
    MAN_ALL_RED,
    MAN_RED1_GREEN2,
    MAN_RED1_AMBER2,
    MAN_GREEN1_RED2,
    MAN_AMBER1_RED2,
    MAN_ALL_AMBER_BLINK
} ManualState;

typedef enum {
    TUNE_INIT = 0,
    TUNE_RED,
    TUNE_GREEN,
    TUNE_AMBER
} TuningState;

typedef struct {
    SystemMode  mode;
    AutoState   auto_state;
    ManualState manual_state;
    TuningState tuning_state;

    uint8_t     time_red;
    uint8_t     time_green;
    uint8_t     time_amber;

    uint8_t     edit_red;
    uint8_t     edit_green;
    uint8_t     edit_amber;

    uint8_t     countdown_r1;
    uint8_t     countdown_r2;
    uint8_t     blink_on;

    uint8_t     toast_active;
    char        toast_msg[17];
    uint32_t    toast_task_id;
} SystemContext;

extern SystemContext g_sys;

void system_init_state(void);
void system_enter_automatic(void);
void system_enter_manual(void);
void system_enter_tuning(void);

bool global_validate_timings(uint8_t red, uint8_t green, uint8_t amber);
void system_show_toast(const char *msg, uint32_t duration_ms);
void system_clear_toast_oneshot(void);

void fsm_system_run(void);  /* Master dispatcher task: period = 10 ms */

#endif /* GLOBAL_H */
