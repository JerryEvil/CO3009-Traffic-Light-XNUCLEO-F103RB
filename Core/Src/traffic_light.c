/* traffic_light.c - Traffic light GPIO output and double-green interlock */
#include "traffic_light.h"
#include "main.h"
#include "hw_config.h"

static TrafficColor s_road1_color = TL_OFF;
static TrafficColor s_road2_color = TL_OFF;
static uint32_t     s_safety_faults = 0u;

static uint8_t color_to_pattern(TrafficColor color) {
    switch (color) {
        case TL_GREEN: return TL_PATTERN_GREEN;
        case TL_AMBER: return TL_PATTERN_AMBER;
        case TL_RED:   return TL_PATTERN_RED;
        case TL_OFF:
        default:       return TL_PATTERN_OFF;
    }
}

#if defined(STM32F103xB)
static uint32_t road_bsrr(uint16_t pin_a, uint16_t pin_b, TrafficColor color) {
    uint8_t pat = color_to_pattern(color);
    uint32_t set = ((pat & 2u) ? pin_a : 0u) | ((pat & 1u) ? pin_b : 0u);
    uint32_t reset = ((uint32_t)pin_a | pin_b) & ~set;
    return set | (reset << 16u);
}
#endif

static void write_road_pins(TrafficRoad road, TrafficColor color) {
    uint8_t pat = color_to_pattern(color);
    GPIO_PinState bit_a = ((pat >> 1u) & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState bit_b = (pat & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET;

    if (road == ROAD_1) {
#if defined(STM32F103xB)
        if (TL1_A_GPIO_Port == TL1_B_GPIO_Port) {
            TL1_A_GPIO_Port->BSRR = road_bsrr(TL1_A_Pin, TL1_B_Pin, color);
        } else
#endif
        {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, bit_a);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, bit_b);
        }
        s_road1_color = color;
    } else {
#if defined(STM32F103xB)
        if (TL2_A_GPIO_Port == TL2_B_GPIO_Port) {
            TL2_A_GPIO_Port->BSRR = road_bsrr(TL2_A_Pin, TL2_B_Pin, color);
        } else
#endif
        {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, bit_a);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, bit_b);
        }
        s_road2_color = color;
    }
}

void traffic_init(void) {
    s_safety_faults = 0u;
    write_road_pins(ROAD_1, TL_RED);
    write_road_pins(ROAD_2, TL_RED);
    HAL_GPIO_WritePin(LED_USER1_GPIO_Port, LED_USER1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_USER2_GPIO_Port, LED_USER2_Pin, GPIO_PIN_RESET);
}

void traffic_set(TrafficRoad road, TrafficColor color) {
    /* Hardware safety interlock: never allow both roads GREEN simultaneously. */
    if (color == TL_GREEN) {
        if ((road == ROAD_1 && s_road2_color == TL_GREEN) ||
            (road == ROAD_2 && s_road1_color == TL_GREEN)) {
            s_safety_faults++;
            write_road_pins(ROAD_1, TL_RED);
            write_road_pins(ROAD_2, TL_RED);
            return;
        }
    }
    write_road_pins(road, color);
}

void traffic_set_pair(TrafficColor road1, TrafficColor road2) {
    if (road1 == TL_GREEN && road2 == TL_GREEN) {
        s_safety_faults++;
        write_road_pins(ROAD_1, TL_RED);
        write_road_pins(ROAD_2, TL_RED);
        return;
    }
#if defined(STM32F103xB)
    if (TL1_A_GPIO_Port == TL1_B_GPIO_Port && TL2_A_GPIO_Port == TL2_B_GPIO_Port &&
        TL1_A_GPIO_Port == TL2_A_GPIO_Port) {
        TL1_A_GPIO_Port->BSRR = road_bsrr(TL1_A_Pin, TL1_B_Pin, road1) |
                                road_bsrr(TL2_A_Pin, TL2_B_Pin, road2);
        s_road1_color = road1;
        s_road2_color = road2;
        return;
    }
#endif
    /* Apply non-green or safe transition order first to avoid transient double-green. */
    if (road1 != TL_GREEN) {
        write_road_pins(ROAD_1, road1);
        write_road_pins(ROAD_2, road2);
    } else {
        write_road_pins(ROAD_2, road2);
        write_road_pins(ROAD_1, road1);
    }
}

TrafficColor traffic_get(TrafficRoad road) {
    return (road == ROAD_1) ? s_road1_color : s_road2_color;
}

char traffic_color_char(TrafficColor color) {
    switch (color) {
        case TL_GREEN: return 'G';
        case TL_AMBER: return 'A';
        case TL_RED:   return 'R';
        case TL_OFF:
        default:       return 'O';
    }
}

uint32_t traffic_get_safety_fault_count(void) {
    return s_safety_faults;
}

void traffic_heartbeat_task(void) {
    HAL_GPIO_TogglePin(LED_USER1_GPIO_Port, LED_USER1_Pin);
}

void traffic_set_alert_led(uint8_t on) {
    HAL_GPIO_WritePin(LED_USER2_GPIO_Port, LED_USER2_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
