/* sch_port.c - Interrupt lock and millisecond timebase */
#include "sch_port.h"
#include "hw_config.h"

#if defined(__ARM_ARCH) && !defined(PROJECT_X_HOST_TEST)
#include "stm32f1xx_hal.h"
#endif

static volatile uint32_t s_uptime_ms = 0u;

uint32_t sch_port_lock(void) {
#if defined(__ARM_ARCH) && !defined(PROJECT_X_HOST_TEST)
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
#else
    return 0u;
#endif
}

void sch_port_unlock(uint32_t primask) {
#if defined(__ARM_ARCH) && !defined(PROJECT_X_HOST_TEST)
    __set_PRIMASK(primask);
#else
    (void)primask;
#endif
}

void sch_port_tick(void) {
    s_uptime_ms += SCHEDULER_TICK_MS;
}

uint32_t sch_port_get_time_ms(void) {
    uint32_t m = sch_port_lock();
    uint32_t t = s_uptime_ms;
    sch_port_unlock(m);
    return t;
}
