/* Minimal STM32F1 HAL stub for host unit tests */
#ifndef STM32F1XX_HAL_H
#define STM32F1XX_HAL_H

#include <stdint.h>
#include <stddef.h>

typedef enum {
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

typedef enum {
    GPIO_PIN_RESET = 0U,
    GPIO_PIN_SET   = 1U
} GPIO_PinState;

typedef struct {
    volatile uint32_t ODR;
    volatile uint32_t IDR;
} GPIO_TypeDef;

#define GPIO_PIN_0      ((uint16_t)0x0001U)
#define GPIO_PIN_1      ((uint16_t)0x0002U)
#define GPIO_PIN_2      ((uint16_t)0x0004U)
#define GPIO_PIN_3      ((uint16_t)0x0008U)
#define GPIO_PIN_4      ((uint16_t)0x0010U)
#define GPIO_PIN_5      ((uint16_t)0x0020U)
#define GPIO_PIN_6      ((uint16_t)0x0040U)
#define GPIO_PIN_7      ((uint16_t)0x0080U)
#define GPIO_PIN_8      ((uint16_t)0x0100U)
#define GPIO_PIN_9      ((uint16_t)0x0200U)
#define GPIO_PIN_10     ((uint16_t)0x0400U)
#define GPIO_PIN_11     ((uint16_t)0x0800U)
#define GPIO_PIN_12     ((uint16_t)0x1000U)
#define GPIO_PIN_13     ((uint16_t)0x2000U)
#define GPIO_PIN_14     ((uint16_t)0x4000U)
#define GPIO_PIN_15     ((uint16_t)0x8000U)

#define GPIO_MODE_INPUT         0x00U
#define GPIO_MODE_OUTPUT_PP     0x01U
#define GPIO_NOPULL             0x00U
#define GPIO_PULLUP             0x01U
#define GPIO_SPEED_FREQ_LOW     0x02U

typedef struct {
    uint32_t Pin;
    uint32_t Mode;
    uint32_t Pull;
    uint32_t Speed;
} GPIO_InitTypeDef;

typedef struct {
    uint32_t dummy;
} TIM_TypeDef;

typedef struct {
    uint32_t Prescaler;
    uint32_t CounterMode;
    uint32_t Period;
    uint32_t ClockDivision;
    uint32_t AutoReloadPreload;
} TIM_Base_InitTypeDef;

typedef struct {
    TIM_TypeDef          *Instance;
    TIM_Base_InitTypeDef  Init;
} TIM_HandleTypeDef;

#define TIM_COUNTERMODE_UP              0x00U
#define TIM_CLOCKDIVISION_DIV1          0x00U
#define TIM_AUTORELOAD_PRELOAD_DISABLE  0x00U

typedef struct {
    uint32_t dummy;
} I2C_TypeDef;

typedef struct {
    uint32_t ClockSpeed;
    uint32_t DutyCycle;
    uint32_t OwnAddress1;
    uint32_t AddressingMode;
    uint32_t DualAddressMode;
    uint32_t OwnAddress2;
    uint32_t GeneralCallMode;
    uint32_t NoStretchMode;
} I2C_InitTypeDef;

typedef struct {
    I2C_TypeDef     *Instance;
    I2C_InitTypeDef  Init;
} I2C_HandleTypeDef;

#define I2C_DUTYCYCLE_2                 0x00U
#define I2C_ADDRESSINGMODE_7BIT         0x00U
#define I2C_DUALADDRESS_DISABLE         0x00U
#define I2C_GENERALCALL_DISABLE         0x00U
#define I2C_NOSTRETCH_DISABLE           0x00U

typedef struct {
    uint32_t PLLState;
    uint32_t PLLSource;
    uint32_t PLLMUL;
} RCC_PLLInitTypeDef;

typedef struct {
    uint32_t OscillatorType;
    uint32_t HSIState;
    uint32_t HSICalibrationValue;
    RCC_PLLInitTypeDef PLL;
} RCC_OscInitTypeDef;

typedef struct {
    uint32_t ClockType;
    uint32_t SYSCLKSource;
    uint32_t AHBCLKDivider;
    uint32_t APB1CLKDivider;
    uint32_t APB2CLKDivider;
} RCC_ClkInitTypeDef;

#define RCC_OSCILLATORTYPE_HSI      0x02U
#define RCC_HSI_ON                  0x01U
#define RCC_HSICALIBRATION_DEFAULT  0x10U
#define RCC_PLL_ON                  0x02U
#define RCC_PLLSOURCE_HSI_DIV2      0x00U
#define RCC_PLL_MUL16               0x0EU
#define RCC_CLOCKTYPE_SYSCLK        0x01U
#define RCC_CLOCKTYPE_HCLK          0x02U
#define RCC_CLOCKTYPE_PCLK1         0x04U
#define RCC_CLOCKTYPE_PCLK2         0x08U
#define RCC_SYSCLKSOURCE_PLLCLK     0x02U
#define RCC_SYSCLK_DIV1             0x00U
#define RCC_HCLK_DIV1               0x00U
#define RCC_HCLK_DIV2               0x04U
#define FLASH_LATENCY_2             0x02U

#define __HAL_RCC_GPIOA_CLK_ENABLE()    do { } while (0)
#define __HAL_RCC_GPIOB_CLK_ENABLE()    do { } while (0)
#define __HAL_RCC_GPIOC_CLK_ENABLE()    do { } while (0)
#define __HAL_RCC_AFIO_CLK_ENABLE()     do { } while (0)
#define __HAL_AFIO_REMAP_SWJ_NOJTAG()   do { } while (0)
#define __HAL_AFIO_REMAP_I2C1_ENABLE()  do { } while (0)

#ifdef PROJECT_X_HOST_TEST
extern GPIO_TypeDef stub_gpioa, stub_gpiob, stub_gpioc;
extern TIM_TypeDef  stub_tim2;
extern I2C_TypeDef  stub_i2c1;
#define GPIOA   (&stub_gpioa)
#define GPIOB   (&stub_gpiob)
#define GPIOC   (&stub_gpioc)
#define TIM2    (&stub_tim2)
#define I2C1    (&stub_i2c1)
#else
static GPIO_TypeDef stub_gpioa __attribute__((unused)), stub_gpiob __attribute__((unused)), stub_gpioc __attribute__((unused));
static TIM_TypeDef  stub_tim2 __attribute__((unused));
static I2C_TypeDef  stub_i2c1 __attribute__((unused));
#define GPIOA   (&stub_gpioa)
#define GPIOB   (&stub_gpiob)
#define GPIOC   (&stub_gpioc)
#define TIM2    (&stub_tim2)
#define I2C1    (&stub_i2c1)
static inline uint32_t __get_PRIMASK(void) { return 0U; }
static inline void __disable_irq(void) {}
static inline void __set_PRIMASK(uint32_t v) { (void)v; }
static inline HAL_StatusTypeDef HAL_Init(void) { return HAL_OK; }
static inline void HAL_Delay(uint32_t ms) { (void)ms; }
static inline HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *c) { (void)c; return HAL_OK; }
static inline HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *c, uint32_t l) { (void)c; (void)l; return HAL_OK; }
static inline void HAL_GPIO_Init(GPIO_TypeDef *g, GPIO_InitTypeDef *i) { (void)g; (void)i; }
static inline void HAL_GPIO_WritePin(GPIO_TypeDef *g, uint16_t p, GPIO_PinState s) { (void)g; (void)p; (void)s; }
static inline GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *g, uint16_t p) { (void)g; (void)p; return GPIO_PIN_SET; }
static inline void HAL_GPIO_TogglePin(GPIO_TypeDef *g, uint16_t p) { (void)g; (void)p; }
static inline HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
static inline HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
static inline HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h) { (void)h; return HAL_OK; }
static inline HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h, uint16_t a, uint8_t *d, uint16_t s, uint32_t t) {
    (void)h; (void)a; (void)d; (void)s; (void)t; return HAL_OK;
}
static inline HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h, uint16_t a, uint8_t *d, uint16_t s, uint32_t t) {
    (void)h; (void)a; (void)d; (void)s; (void)t; return HAL_OK;
}
static inline HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t a, uint32_t tr, uint32_t t) {
    (void)h; (void)a; (void)tr; (void)t; return HAL_OK;
}
#endif

#ifdef PROJECT_X_HOST_TEST
HAL_StatusTypeDef HAL_Init(void);
void HAL_Delay(uint32_t ms);
HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *c);
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *c, uint32_t l);
void HAL_GPIO_Init(GPIO_TypeDef *g, GPIO_InitTypeDef *i);
void HAL_GPIO_WritePin(GPIO_TypeDef *g, uint16_t p, GPIO_PinState s);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *g, uint16_t p);
void HAL_GPIO_TogglePin(GPIO_TypeDef *g, uint16_t p);
HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h, uint16_t a, uint8_t *d, uint16_t s, uint32_t t);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h, uint16_t a, uint8_t *d, uint16_t s, uint32_t t);
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t a, uint32_t tr, uint32_t t);
#endif

#endif /* STM32F1XX_HAL_H */
