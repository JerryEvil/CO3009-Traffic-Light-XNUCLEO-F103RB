/* main.h - Pin definitions and peripheral handles for XNUCLEO-F103RB */
#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

/* ---- Traffic Light 1 (Grove D3-D4 -> PB3, PB5) ---- */
#define TL1_A_GPIO_Port     GPIOB
#define TL1_A_Pin           GPIO_PIN_3
#define TL1_B_GPIO_Port     GPIOB
#define TL1_B_Pin           GPIO_PIN_5

/* ---- Traffic Light 2 (Grove D5-D6 -> PB4, PB10) ---- */
#define TL2_A_GPIO_Port     GPIOB
#define TL2_A_Pin           GPIO_PIN_4
#define TL2_B_GPIO_Port     GPIOB
#define TL2_B_Pin           GPIO_PIN_10

/* ---- Buttons (Grove D7-D8 -> PA8, PA9; D9-D10 -> PC7, PB6; USER -> PC13) ---- */
#define BTN_1_GPIO_Port     GPIOA
#define BTN_1_Pin           GPIO_PIN_8
#define BTN_2_GPIO_Port     GPIOA
#define BTN_2_Pin           GPIO_PIN_9
#define BTN_3_GPIO_Port     GPIOC
#define BTN_3_Pin           GPIO_PIN_7
#define BTN_4_GPIO_Port     GPIOB
#define BTN_4_Pin           GPIO_PIN_6
#define BTN_USER_GPIO_Port  GPIOC
#define BTN_USER_Pin        GPIO_PIN_13

/* ---- On-board LEDs (XNUCLEO-F103RB) ---- */
#define LED_USER1_GPIO_Port GPIOA
#define LED_USER1_Pin       GPIO_PIN_5
#define LED_USER2_GPIO_Port GPIOC
#define LED_USER2_Pin       GPIO_PIN_9

/* ---- Shared Peripheral Handles (defined in main.c / test harness) ---- */
extern I2C_HandleTypeDef hi2c1;
extern TIM_HandleTypeDef htim2;

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
