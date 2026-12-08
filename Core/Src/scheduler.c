/* scheduler.c - Sorted delta-list cooperative scheduler with O(1) tick update */
#include "scheduler.h"
#include "sch_port.h"
#include <string.h>

static sTask    SCH_tasks_G[SCH_MAX_TASKS];
static uint8_t  SCH_count = 0u;
static volatile uint32_t s_overdue_ticks = 0u;
static uint32_t s_next_task_id = 0u;
static uint8_t  s_error_code = ERROR_SCH_NONE;

/* Tracks currently executing task so self-deletion prevents periodic re-insertion. */
static uint32_t s_running_task_id = NO_TASK_ID;
static uint8_t  s_running_deleted = 0u;

static uint32_t allocate_task_id(void) {
    uint8_t used;
    do {
        ++s_next_task_id;
        used = (uint8_t)(s_next_task_id == NO_TASK_ID || s_next_task_id == s_running_task_id);
        for (uint8_t i = 0u; i < SCH_count; i++) {
            if (SCH_tasks_G[i].TaskID == s_next_task_id) used = 1u;
        }
    } while (used != 0u);
    return s_next_task_id;
}

/* Apply elapsed ISR ticks to the existing delta list, with interrupts masked. */
static void apply_overdue_ticks_locked(void) {
    uint32_t remaining = s_overdue_ticks;
    if (remaining == 0u) return;
    for (uint8_t i = 0u; i < SCH_count && remaining > 0u; i++) {
        uint32_t delta = SCH_tasks_G[i].Delay;
        if (delta <= remaining) {
            remaining -= delta;
            SCH_tasks_G[i].Delay = 0u;
            SCH_tasks_G[i].RunMe = 1u;
        } else {
            SCH_tasks_G[i].Delay = delta - remaining;
            remaining = 0u;
        }
    }
    s_overdue_ticks = 0u;
}

static uint32_t insert_task_locked(void (*pFunc)(void), uint32_t delay, uint32_t period, uint32_t id) {
    if (SCH_count >= SCH_MAX_TASKS) {
        s_error_code = ERROR_SCH_TOO_MANY_TASKS;
        return NO_TASK_ID;
    }

    uint8_t idx = 0u;
    uint32_t sum = 0u;
    while (idx < SCH_count && SCH_tasks_G[idx].Delay <= (delay - sum)) {
        sum += SCH_tasks_G[idx].Delay;
        idx++;
    }

    for (uint8_t i = SCH_count; i > idx; i--) {
        SCH_tasks_G[i] = SCH_tasks_G[i - 1u];
    }

    sTask *slot = &SCH_tasks_G[idx];
    slot->pTask = pFunc;
    slot->Delay = delay - sum;
    slot->Period = period;
    slot->TaskID = id;
    slot->RunMe = (uint8_t)(idx == 0u && slot->Delay == 0u);

    if (idx < SCH_count) {
        SCH_tasks_G[idx + 1u].Delay -= slot->Delay;
        if (idx == 0u) {
            SCH_tasks_G[1].RunMe = 0u;
        }
    }

    SCH_count++;
    return id;
}

void SCH_Init(void) {
    uint32_t m = sch_port_lock();
    memset(SCH_tasks_G, 0, sizeof(SCH_tasks_G));
    SCH_count = 0u;
    s_overdue_ticks = 0u;
    s_next_task_id = 0u;
    s_error_code = ERROR_SCH_NONE;
    s_running_task_id = NO_TASK_ID;
    s_running_deleted = 0u;
    sch_port_unlock(m);
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    if (pFunc == NULL) {
        s_error_code = ERROR_SCH_NULL_TASK;
        return NO_TASK_ID;
    }
    uint32_t m = sch_port_lock();
    uint32_t id = allocate_task_id();
    apply_overdue_ticks_locked();
    uint32_t res = insert_task_locked(pFunc, DELAY, PERIOD, id);
    sch_port_unlock(m);
    return res;
}

/* Strictly O(1): inspects and updates only head task SCH_tasks_G[0]. */
void SCH_Update(void) {
    sch_port_tick();
    if (SCH_count == 0u) {
        return;
    }
    if (SCH_tasks_G[0].Delay > 0u) {
        SCH_tasks_G[0].Delay--;
        if (SCH_tasks_G[0].Delay == 0u) SCH_tasks_G[0].RunMe = 1u;
    } else {
        SCH_tasks_G[0].RunMe = 1u;
        if (s_overdue_ticks != UINT32_MAX) s_overdue_ticks++;
    }
}

void SCH_Dispatch_Tasks(void) {
    while (1) {
        sTask current;
        uint32_t m = sch_port_lock();
        apply_overdue_ticks_locked();
        if (SCH_count == 0u || SCH_tasks_G[0].RunMe == 0u) {
            sch_port_unlock(m);
            break;
        }

        current = SCH_tasks_G[0];

        /* Pop head element immediately; successor already holds relative Delay from head. */
        for (uint8_t j = 0u; (j + 1u) < SCH_count; j++) {
            SCH_tasks_G[j] = SCH_tasks_G[j + 1u];
        }
        SCH_count--;
        memset(&SCH_tasks_G[SCH_count], 0, sizeof(sTask));
        if (SCH_count > 0u && SCH_tasks_G[0].Delay == 0u) {
            SCH_tasks_G[0].RunMe = 1u;
        }

        s_running_task_id = current.TaskID;
        s_running_deleted = 0u;
        sch_port_unlock(m);

        current.pTask();

        m = sch_port_lock();
        apply_overdue_ticks_locked();
        uint8_t deleted_during_run = s_running_deleted;
        s_running_task_id = NO_TASK_ID;
        s_running_deleted = 0u;
        if (current.Period > 0u && !deleted_during_run) {
            (void)insert_task_locked(current.pTask, current.Period, current.Period, current.TaskID);
        }
        sch_port_unlock(m);
    }
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (taskID == NO_TASK_ID) {
        return 0u;
    }
    uint8_t found = 0u;
    uint32_t m = sch_port_lock();
    apply_overdue_ticks_locked();
    if (s_running_task_id == taskID) {
        s_running_deleted = 1u;
        sch_port_unlock(m);
        return 1u;
    }
    for (uint8_t i = 0u; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID != taskID) {
            continue;
        }
        if ((i + 1u) < SCH_count) {
            uint32_t d = SCH_tasks_G[i].Delay;
            uint32_t next = SCH_tasks_G[i + 1u].Delay;
            SCH_tasks_G[i + 1u].Delay = (UINT32_MAX - next < d) ? UINT32_MAX : next + d;
            if (i == 0u && SCH_tasks_G[i + 1u].Delay == 0u) {
                SCH_tasks_G[i + 1u].RunMe = 1u;
            }
        }
        for (uint8_t j = i; (j + 1u) < SCH_count; j++) {
            SCH_tasks_G[j] = SCH_tasks_G[j + 1u];
        }
        SCH_count--;
        memset(&SCH_tasks_G[SCH_count], 0, sizeof(sTask));
        found = 1u;
        break;
    }
    sch_port_unlock(m);
    if (!found) {
        s_error_code = ERROR_SCH_CANNOT_DELETE;
    }
    return found;
}

uint8_t SCH_Get_Task_Count(void) {
    uint32_t m = sch_port_lock();
    uint8_t c = SCH_count;
    sch_port_unlock(m);
    return c;
}

uint8_t SCH_Get_Error(void) {
    return s_error_code;
}
