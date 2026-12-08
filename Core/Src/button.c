/* button.c - Debounced button input with long-press and repeat */
#include "button.h"
#include "main.h"
#include "hw_config.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    GPIO_PinState active_level;
} ButtonHwMap;

static GPIO_TypeDef *get_btn_port(ButtonId id) {
    switch (id) {
        case BTN_ID_MODE: return BTN_1_GPIO_Port;
        case BTN_ID_INC:  return BTN_2_GPIO_Port;
        case BTN_ID_DEC:  return BTN_3_GPIO_Port;
        case BTN_ID_SET:  return BTN_4_GPIO_Port;
        case BTN_ID_USER: return BTN_USER_GPIO_Port;
        default:          return BTN_1_GPIO_Port;
    }
}

static uint16_t get_btn_pin(ButtonId id) {
    switch (id) {
        case BTN_ID_MODE: return BTN_1_Pin;
        case BTN_ID_INC:  return BTN_2_Pin;
        case BTN_ID_DEC:  return BTN_3_Pin;
        case BTN_ID_SET:  return BTN_4_Pin;
        case BTN_ID_USER: return BTN_USER_Pin;
        default:          return BTN_1_Pin;
    }
}

static GPIO_PinState get_btn_active(ButtonId id) {
    return (id == BTN_ID_USER) ? BTN_USER_ACTIVE_STATE : BUTTON_ACTIVE_STATE;
}

static uint8_t  s_reg0[BTN_COUNT];
static uint8_t  s_reg1[BTN_COUNT];
static uint8_t  s_reg2[BTN_COUNT];
static uint8_t  s_stable[BTN_COUNT];
static uint8_t  s_pressed_flag[BTN_COUNT];
static uint8_t  s_long_flag[BTN_COUNT];
static uint16_t s_hold_ticks[BTN_COUNT];

void button_init(void) {
    for (uint8_t i = 0u; i < (uint8_t)BTN_COUNT; i++) {
        s_reg0[i] = 0u;
        s_reg1[i] = 0u;
        s_reg2[i] = 0u;
        s_stable[i] = 0u;
        s_pressed_flag[i] = 0u;
        s_long_flag[i] = 0u;
        s_hold_ticks[i] = 0u;
    }
}

void button_reading(void) {
    for (uint8_t i = 0u; i < (uint8_t)BTN_COUNT; i++) {
        ButtonId id = (ButtonId)i;
        GPIO_PinState raw_pin = HAL_GPIO_ReadPin(get_btn_port(id), get_btn_pin(id));
        uint8_t raw = (raw_pin == get_btn_active(id)) ? 1u : 0u;

        s_reg2[i] = s_reg1[i];
        s_reg1[i] = s_reg0[i];
        s_reg0[i] = raw;

        if (s_reg0[i] == s_reg1[i] && s_reg1[i] == s_reg2[i]) {
            if (s_stable[i] != s_reg0[i]) {
                s_stable[i] = s_reg0[i];
                if (s_stable[i] == 1u) {
                    s_pressed_flag[i] = 1u;
                    s_hold_ticks[i] = 0u;
                } else {
                    s_hold_ticks[i] = 0u;
                }
            } else if (s_stable[i] == 1u) {
                if (s_hold_ticks[i] < BUTTON_LONG_PRESS_TICKS) {
                    s_hold_ticks[i]++;
                    if (s_hold_ticks[i] == BUTTON_LONG_PRESS_TICKS) {
                        s_long_flag[i] = 1u;
                        s_pressed_flag[i] = 1u; /* trigger first repeat tick */
                    }
                } else {
                    s_hold_ticks[i]++;
                    if ((s_hold_ticks[i] - BUTTON_LONG_PRESS_TICKS) >= BUTTON_REPEAT_TICKS) {
                        s_hold_ticks[i] = BUTTON_LONG_PRESS_TICKS;
                        s_pressed_flag[i] = 1u;
                    }
                }
            }
        }
    }
}

uint8_t button_is_pressed(ButtonId id) {
    if (id >= BTN_COUNT) {
        return 0u;
    }
    if (s_pressed_flag[id] != 0u) {
        s_pressed_flag[id] = 0u;
        return 1u;
    }
    return 0u;
}

uint8_t button_is_long_pressed(ButtonId id) {
    if (id >= BTN_COUNT) {
        return 0u;
    }
    if (s_long_flag[id] != 0u) {
        s_long_flag[id] = 0u;
        return 1u;
    }
    return 0u;
}

uint8_t button_is_held(ButtonId id) {
    if (id >= BTN_COUNT) {
        return 0u;
    }
    return s_stable[id];
}

void button_clear_all_flags(void) {
    for (uint8_t i = 0u; i < (uint8_t)BTN_COUNT; i++) {
        s_pressed_flag[i] = 0u;
        s_long_flag[i] = 0u;
    }
}
