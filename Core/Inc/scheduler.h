/* scheduler.h - Cooperative O(1) delta-list scheduler */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define SCH_MAX_TASKS               24u
#define NO_TASK_ID                  0u

/* Error codes */
#define ERROR_SCH_NONE              0u
#define ERROR_SCH_TOO_MANY_TASKS    1u
#define ERROR_SCH_CANNOT_DELETE     2u
#define ERROR_SCH_NULL_TASK         3u

typedef struct {
    void     (*pTask)(void);    /* Pointer to task function */
    uint32_t Delay;             /* Relative delay in ticks from previous task */
    uint32_t Period;            /* Period in ticks (0 = one-shot task) */
    uint8_t  RunMe;             /* Ready-to-run flag (only valid for head) */
    uint32_t TaskID;            /* Unique non-zero task identifier */
} sTask;

void     SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Update(void);
void     SCH_Dispatch_Tasks(void);

uint8_t  SCH_Get_Task_Count(void);
uint8_t  SCH_Get_Error(void);

#endif /* SCHEDULER_H */
