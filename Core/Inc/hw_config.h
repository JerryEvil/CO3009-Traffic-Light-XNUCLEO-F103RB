/* hw_config.h - Hardware configuration, lamp truth table, and I2C addresses */
#ifndef HW_CONFIG_H
#define HW_CONFIG_H

#include "stm32f1xx_hal.h"

/* Set to 1 to build standalone hardware test mode */
#ifndef HW_TEST_MODE
#define HW_TEST_MODE            0
#endif

/* Cooperative scheduler tick interval in milliseconds (TIM2 interrupt). */
#define SCHEDULER_TICK_MS       10u

/* 2-bit traffic light encoding (A = MSB, B = LSB) for ACLAB_HCMUT modules */
#define TL_PATTERN_OFF          0u  /* (A=0, B=0) */
#define TL_PATTERN_AMBER        1u  /* (A=0, B=1) */
#define TL_PATTERN_GREEN        2u  /* (A=1, B=0) */
#define TL_PATTERN_RED          3u  /* (A=1, B=1) */

/* Active button logic levels (Grove and on-board USER buttons are Active-LOW). */
#define BUTTON_ACTIVE_STATE     GPIO_PIN_RESET
#define BTN_USER_ACTIVE_STATE   GPIO_PIN_RESET

/* I2C 7-bit addresses */
#define DHT20_I2C_ADDR_7BIT     0x38u
#define LCD_I2C_ADDR_OVERRIDE   0x00u   /* 0 = auto-detect 0x27, 0x3F, or 0x21 during lcd_init() */
#define LCD_I2C_ADDR_PRIMARY    0x27u
#define LCD_I2C_ADDR_ALT        0x3Fu
#define LCD_I2C_ADDR_OHSTEM     0x21u

#endif /* HW_CONFIG_H */
