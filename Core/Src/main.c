/* main.c - STM32F103RB two-road traffic light firmware (CO3009) */
#include "main.h"
#include "hw_config.h"
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "dht20.h"
#include "lcd.h"
#include "global.h"
#include "fsm_display.h"

I2C_HandleTypeDef hi2c1;
TIM_HandleTypeDef htim2;

#if HW_TEST_MODE == 1
volatile uint8_t g_i2c_found[8];
volatile uint8_t g_i2c_found_count = 0u;
#endif

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim != NULL && htim->Instance == TIM2) {
        SCH_Update();
    }
}

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_TIM2_Init();

#if HW_TEST_MODE == 1
    /* Standalone hardware test mode: I2C bus scan (detected 7-bit addresses stored in g_i2c_found[]). */
    uint8_t idx = 0u;
    for (uint8_t addr = 1u; addr < 128u; addr++) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1u), 1u, 10u) == HAL_OK) {
            if (idx < 8u) {
                g_i2c_found[idx++] = addr;
            }
        }
    }
    g_i2c_found_count = idx;

    /* Hardware test loop: PA5 heartbeat, 4-state sweep on TL1/TL2, BTN_1 -> PC9 indicator. */
    uint8_t pattern = 0u;
    while (1) {
        HAL_GPIO_TogglePin(LED_USER1_GPIO_Port, LED_USER1_Pin);
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, ((pattern >> 1u) & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, (pattern & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, ((pattern >> 1u) & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, (pattern & 1u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        pattern = (uint8_t)((pattern + 1u) & 0x03u);

        if (HAL_GPIO_ReadPin(BTN_1_GPIO_Port, BTN_1_Pin) == BUTTON_ACTIVE_STATE) {
            HAL_GPIO_WritePin(LED_USER2_GPIO_Port, LED_USER2_Pin, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(LED_USER2_GPIO_Port, LED_USER2_Pin, GPIO_PIN_RESET);
        }
        HAL_Delay(1500u);
    }
#else
    SCH_Init();
    software_timer_init();
    button_init();
    traffic_init();
    dht20_init();
    lcd_init();
    system_init_state();

    /* Register cooperative tasks (tick = 10 ms). */
    (void)SCH_Add_Task(software_timer_run,     0u,   1u);   /* every 10 ms */
    (void)SCH_Add_Task(button_reading,         0u,   1u);   /* every 10 ms */
    (void)SCH_Add_Task(fsm_system_run,         1u,   1u);   /* every 10 ms (1 tick offset) */
    (void)SCH_Add_Task(fsm_display_run,        2u,  20u);   /* every 200 ms */
    (void)SCH_Add_Task(dht20_task_trigger,     5u, 200u);   /* every 2000 ms (+80 ms one-shot) */
    (void)SCH_Add_Task(traffic_heartbeat_task, 0u,  50u);   /* every 500 ms (PA5 1 Hz blink) */
    system_show_toast("TRAFFIC LIGHT OK", 1500u);           /* startup one-shot toast */

    if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK) {
        Error_Handler();
    }

    while (1) {
        SCH_Dispatch_Tasks();
    }
#endif
}

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK; /* 64 MHz */
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;         /* APB1 = 32 MHz, TIM2 = 64 MHz */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_I2C1_Init(void) {
    /* I2C1 remapped to PB8 (SCL) / PB9 (SDA) in HAL_I2C_MspInit */
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000u;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0u;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0u;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_TIM2_Init(void) {
    /* 64 MHz / ((6399 + 1) * (99 + 1)) = 100 Hz (10 ms tick) */
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 6399u;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 99u;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();

    /* Free PB3 (JTDO) and PB4 (NJTRST) while keeping SWD active (PA13/PA14). */
    __HAL_AFIO_REMAP_SWJ_NOJTAG();

    /* Default outputs LOW */
    HAL_GPIO_WritePin(GPIOA, LED_USER1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, TL1_A_Pin | TL1_B_Pin | TL2_A_Pin | TL2_B_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, LED_USER2_Pin, GPIO_PIN_RESET);

    /* Outputs: PA5 */
    GPIO_InitStruct.Pin = LED_USER1_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* Outputs: PB3, PB4, PB5, PB10 */
    GPIO_InitStruct.Pin = TL1_A_Pin | TL1_B_Pin | TL2_A_Pin | TL2_B_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* Outputs: PC9 */
    GPIO_InitStruct.Pin = LED_USER2_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* Inputs: PA8 (BTN_1), PA9 (BTN_2) */
    GPIO_InitStruct.Pin = BTN_1_Pin | BTN_2_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* Inputs: PB6 (BTN_4) */
    GPIO_InitStruct.Pin = BTN_4_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* Inputs: PC7 (BTN_3), PC13 (BTN_USER) */
    GPIO_InitStruct.Pin = BTN_3_Pin | BTN_USER_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

void Error_Handler(void) {
    while (1) {
        HAL_GPIO_TogglePin(LED_USER2_GPIO_Port, LED_USER2_Pin);
        HAL_Delay(100u);
    }
}
