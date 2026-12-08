/* traffic_light.h - Two-road traffic light driver with safety interlock */
#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include <stdint.h>

typedef enum {
    ROAD_1 = 1,
    ROAD_2 = 2
} TrafficRoad;

typedef enum {
    TL_OFF   = 0,
    TL_GREEN = 1,
    TL_AMBER = 2,
    TL_RED   = 3
} TrafficColor;

void         traffic_init(void);
void         traffic_set(TrafficRoad road, TrafficColor color);
void         traffic_set_pair(TrafficColor road1, TrafficColor road2);
TrafficColor traffic_get(TrafficRoad road);
char         traffic_color_char(TrafficColor color);
uint32_t     traffic_get_safety_fault_count(void);

/* On-board indicator tasks (keeps all HAL_GPIO_* inside driver layer). */
void         traffic_heartbeat_task(void);
void         traffic_set_alert_led(uint8_t on);

#endif /* TRAFFIC_LIGHT_H */
