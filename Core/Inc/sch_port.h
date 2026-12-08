/* sch_port.h - Critical section and tick timebase port */
#ifndef SCH_PORT_H
#define SCH_PORT_H

#include <stdint.h>

uint32_t sch_port_lock(void);
void     sch_port_unlock(uint32_t primask);
void     sch_port_tick(void);
uint32_t sch_port_get_time_ms(void);

#endif /* SCH_PORT_H */
