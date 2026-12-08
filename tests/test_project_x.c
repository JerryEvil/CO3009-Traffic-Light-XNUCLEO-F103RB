/* Host unit and integration tests for scheduler, drivers, and FSMs */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"
#include "main.h"
#include "hw_config.h"
#include "sch_port.h"
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "dht20.h"
#include "lcd.h"
#include "global.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "fsm_display.h"

/* ---- HAL Mock State ---- */
GPIO_TypeDef stub_gpioa, stub_gpiob, stub_gpioc;
TIM_TypeDef  stub_tim2;
I2C_TypeDef  stub_i2c1;
I2C_HandleTypeDef hi2c1;
TIM_HandleTypeDef htim2;

static uint8_t  mock_dht_rx[7] = {0};
static uint8_t  mock_dht_tx_count = 0u;
static uint8_t  mock_dht_fail = 0u;
static uint8_t  mock_lcd_addr_ok = 0x3Fu; /* Test fallback auto-detect 0x3F */
static uint32_t mock_lcd_i2c_writes = 0u;
static uint32_t mock_lcd_fail_at = 0u;

HAL_StatusTypeDef HAL_Init(void) { return HAL_OK; }
void HAL_Delay(uint32_t ms) { (void)ms; }
HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *c) { (void)c; return HAL_OK; }
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *c, uint32_t l) { (void)c; (void)l; return HAL_OK; }
void HAL_GPIO_Init(GPIO_TypeDef *g, GPIO_InitTypeDef *i) { (void)g; (void)i; }
HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h) { (void)h; return HAL_OK; }

void HAL_GPIO_WritePin(GPIO_TypeDef *g, uint16_t pin, GPIO_PinState state) {
    if (state == GPIO_PIN_SET) {
        g->ODR |= pin;
    } else {
        g->ODR &= (uint16_t)(~pin);
    }
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *g, uint16_t pin) {
    return ((g->IDR & pin) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *g, uint16_t pin) {
    g->ODR ^= pin;
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h, uint16_t addr, uint8_t *d, uint16_t s, uint32_t t) {
    (void)h; (void)t;
    uint8_t addr7 = (uint8_t)(addr >> 1u);
    if (addr7 == DHT20_I2C_ADDR_7BIT) {
        if (mock_dht_fail != 0u) return HAL_ERROR;
        if (s >= 1u && d[0] == 0xACu) {
            mock_dht_tx_count++;
        }
        return HAL_OK;
    }
    if (addr7 == 0x27u || addr7 == 0x3Fu || addr7 == 0x21u) {
        mock_lcd_i2c_writes++;
        if (mock_lcd_i2c_writes == mock_lcd_fail_at) return HAL_ERROR;
        return HAL_OK;
    }
    return HAL_ERROR;
}

HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h, uint16_t addr, uint8_t *d, uint16_t s, uint32_t t) {
    (void)h; (void)t;
    uint8_t addr7 = (uint8_t)(addr >> 1u);
    if (addr7 == DHT20_I2C_ADDR_7BIT) {
        if (mock_dht_fail != 0u) return HAL_ERROR;
        if (s == 1u) {
            d[0] = 0x18u; /* calibrated */
            return HAL_OK;
        }
        if (s == 7u) {
            memcpy(d, mock_dht_rx, 7u);
            return HAL_OK;
        }
    }
    return HAL_ERROR;
}

HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t addr, uint32_t tr, uint32_t t) {
    (void)h; (void)tr; (void)t;
    uint8_t addr7 = (uint8_t)(addr >> 1u);
    if (addr7 == mock_lcd_addr_ok || addr7 == DHT20_I2C_ADDR_7BIT) {
        return HAL_OK;
    }
    return HAL_ERROR;
}

/* ---- Test Framework ---- */
static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); } \
} while (0)

static void reset_hw_inputs(void) {
    memset(&stub_gpioa, 0, sizeof(stub_gpioa));
    memset(&stub_gpiob, 0, sizeof(stub_gpiob));
    memset(&stub_gpioc, 0, sizeof(stub_gpioc));
    /* Buttons default released (pull-up -> SET) */
    stub_gpioa.IDR = 0xFFFFu;
    stub_gpiob.IDR = 0xFFFFu;
    stub_gpioc.IDR = 0xFFFFu;
    mock_dht_fail = 0u;
    mock_dht_tx_count = 0u;
    mock_lcd_i2c_writes = 0u;
    mock_lcd_fail_at = 0u;
}

static void set_btn_raw(ButtonId id, uint8_t pressed) {
    GPIO_TypeDef *port = BTN_1_GPIO_Port;
    uint16_t pin = BTN_1_Pin;
    switch (id) {
        case BTN_ID_MODE: port = BTN_1_GPIO_Port; pin = BTN_1_Pin; break;
        case BTN_ID_INC:  port = BTN_2_GPIO_Port; pin = BTN_2_Pin; break;
        case BTN_ID_DEC:  port = BTN_3_GPIO_Port; pin = BTN_3_Pin; break;
        case BTN_ID_SET:  port = BTN_4_GPIO_Port; pin = BTN_4_Pin; break;
        case BTN_ID_USER: port = BTN_USER_GPIO_Port; pin = BTN_USER_Pin; break;
        default: break;
    }
    if (pressed) port->IDR &= (uint16_t)(~pin);
    else         port->IDR |= pin;
}

static uint8_t calc_crc8(const uint8_t *buf, uint8_t len) {
    uint8_t crc = 0xFFu;
    for (uint8_t i = 0u; i < len; i++) {
        crc ^= buf[i];
        for (uint8_t b = 0u; b < 8u; b++) {
            crc = (crc & 0x80u) ? (uint8_t)((crc << 1u) ^ 0x31u) : (uint8_t)(crc << 1u);
        }
    }
    return crc;
}

static void make_dht20_frame(uint8_t out[7], float temp_c, float humi_pct) {
    uint32_t raw_h = (uint32_t)((humi_pct / 100.0) * 1048576.0 + 0.5);
    uint32_t raw_t = (uint32_t)(((temp_c + 50.0) / 200.0) * 1048576.0 + 0.5);
    out[0] = 0x18u;
    out[1] = (uint8_t)((raw_h >> 12u) & 0xFFu);
    out[2] = (uint8_t)((raw_h >> 4u) & 0xFFu);
    out[3] = (uint8_t)(((raw_h & 0x0Fu) << 4u) | ((raw_t >> 16u) & 0x0Fu));
    out[4] = (uint8_t)((raw_t >> 8u) & 0xFFu);
    out[5] = (uint8_t)(raw_t & 0xFFu);
    out[6] = calc_crc8(out, 6u);
}

static void tick_scheduler(uint32_t ticks) {
    for (uint32_t i = 0u; i < ticks; i++) {
        SCH_Update();
        SCH_Dispatch_Tasks();
    }
}

/* ---- Scheduler Test Helpers ---- */
static char     s_log[64];
static uint32_t s_log_ticks[64];
static uint8_t  s_log_len = 0u;
static uint32_t s_sim_tick = 0u;
static uint32_t s_self_del_id = NO_TASK_ID;
static uint8_t s_first, s_second, s_new;
static void overdue_first(void) { s_first++; }
static void overdue_second(void) { s_second++; }
static void overdue_new(void) { s_new++; }
static void busy_five(void) { for (uint8_t i = 0u; i < 5u; i++) SCH_Update(); }
static void busy_add(void) {
    for (uint8_t i = 0u; i < 4u; i++) SCH_Update();
    (void)SCH_Add_Task(overdue_new, 2u, 0u);
}

static void task_a(void) { s_log[s_log_len] = 'A'; s_log_ticks[s_log_len++] = s_sim_tick; }
static void task_b(void) { s_log[s_log_len] = 'B'; s_log_ticks[s_log_len++] = s_sim_tick; }
static void task_c(void) { s_log[s_log_len] = 'C'; s_log_ticks[s_log_len++] = s_sim_tick; }
static void task_one(void) { s_log[s_log_len] = '1'; s_log_ticks[s_log_len++] = s_sim_tick; }
static void task_self_del(void) {
    s_log[s_log_len] = 'S';
    s_log_ticks[s_log_len++] = s_sim_tick;
    (void)SCH_Delete_Task(s_self_del_id);
}

static void run_sim_ticks(uint32_t n) {
    for (uint32_t i = 0u; i < n; i++) {
        s_sim_tick++;
        SCH_Update();
        SCH_Dispatch_Tasks();
    }
}

/* ---- Test Groups ---- */
static void test_scheduler(void) {
    SCH_Init();
    s_log_len = 0u;
    s_sim_tick = 0u;

    CHECK(SCH_Add_Task(NULL, 1u, 1u) == NO_TASK_ID, "SCH: reject NULL task");
    CHECK(SCH_Get_Error() == ERROR_SCH_NULL_TASK, "SCH: NULL error code");

    /* Insert out-of-order delays: C(5), A(2), B(2 FIFO), OneShot(3, period=0) */
    uint32_t id_c = SCH_Add_Task(task_c, 5u, 0u);
    uint32_t id_a = SCH_Add_Task(task_a, 2u, 4u);
    uint32_t id_b = SCH_Add_Task(task_b, 2u, 0u);
    uint32_t id_o = SCH_Add_Task(task_one, 3u, 0u);
    CHECK(id_c != NO_TASK_ID && id_a != NO_TASK_ID && id_b != NO_TASK_ID && id_o != NO_TASK_ID,
          "SCH: add 4 tasks ok");
    CHECK(SCH_Get_Task_Count() == 4u, "SCH: count == 4");

    /* Delete middle task_one(3) BEFORE it fires; verify task_c still fires at tick 5 */
    CHECK(SCH_Delete_Task(id_o) == 1u, "SCH: delete middle task returns 1");
    CHECK(SCH_Get_Task_Count() == 3u, "SCH: count == 3 after delete");

    run_sim_ticks(6u);
    s_log[s_log_len] = '\0';
    CHECK(strcmp(s_log, "ABCA") == 0, "SCH: FIFO AB at tick 2, C at tick 5, periodic A at tick 6");
    CHECK(s_log_ticks[0] == 2u && s_log_ticks[1] == 2u && s_log_ticks[2] == 5u && s_log_ticks[3] == 6u,
          "SCH: exact fire ticks preserved after delete");
    CHECK(SCH_Get_Task_Count() == 1u, "SCH: one-shot tasks auto-removed, only periodic A remains");

    /* Self-deleting periodic task */
    SCH_Init();
    s_log_len = 0u;
    s_sim_tick = 0u;
    s_self_del_id = SCH_Add_Task(task_self_del, 2u, 2u);
    run_sim_ticks(7u);
    CHECK(s_log_len == 1u && s_log[0] == 'S', "SCH: self-deleting periodic task runs once");
    CHECK(SCH_Get_Task_Count() == 0u, "SCH: queue empty after self-delete");

    /* Invalid delete + full queue */
    CHECK(SCH_Delete_Task(9999u) == 0u, "SCH: delete unknown ID returns 0");
    SCH_Init();
    for (uint8_t i = 0u; i < SCH_MAX_TASKS; i++) {
        CHECK(SCH_Add_Task(task_one, 10u + i, 0u) != NO_TASK_ID, "SCH: fill capacity");
    }
    CHECK(SCH_Add_Task(task_one, 50u, 0u) == NO_TASK_ID, "SCH: reject when full");
    CHECK(SCH_Get_Error() == ERROR_SCH_TOO_MANY_TASKS, "SCH: full error code");

    SCH_Init();
    s_first = s_second = s_new = 0u;
    (void)SCH_Add_Task(busy_five, 0u, 0u);
    (void)SCH_Add_Task(overdue_first, 1u, 0u);
    (void)SCH_Add_Task(overdue_second, 3u, 0u);
    SCH_Dispatch_Tasks();
    CHECK(s_first == 1u && s_second == 1u, "SCH: both overdue one-shots dispatch after busy task");

    SCH_Init();
    s_first = s_second = s_new = 0u;
    (void)SCH_Add_Task(busy_add, 0u, 0u);
    (void)SCH_Add_Task(overdue_first, 1u, 0u);
    (void)SCH_Add_Task(overdue_second, 3u, 0u);
    SCH_Dispatch_Tasks();
    CHECK(s_first == 1u && s_second == 1u && s_new == 0u, "SCH: new task unaffected by prior overdue ticks");
    SCH_Update(); SCH_Dispatch_Tasks();
    CHECK(s_new == 0u, "SCH: new task not early");
    SCH_Update(); SCH_Dispatch_Tasks();
    CHECK(s_new == 1u, "SCH: new task fires after its two ticks");

    SCH_Init();
    s_first = s_second = s_new = 0u;
    uint32_t far = SCH_Add_Task(overdue_first, UINT32_MAX, 0u);
    uint32_t near = SCH_Add_Task(overdue_second, UINT32_MAX - 5u, 0u);
    CHECK(far != NO_TASK_ID && near != NO_TASK_ID, "SCH: max delays accepted");
    CHECK(SCH_Delete_Task(near) == 1u, "SCH: delete near max delta");
    (void)SCH_Add_Task(overdue_new, 2u, 0u);
    SCH_Update(); SCH_Dispatch_Tasks();
    SCH_Update(); SCH_Dispatch_Tasks();
    CHECK(s_new == 1u && s_first == 0u && s_second == 0u, "SCH: large delays do not wrap early");
    CHECK(SCH_Delete_Task(far) == 1u && SCH_Get_Task_Count() == 0u, "SCH: far task remains deletable");
}

static void test_software_timer_and_traffic(void) {
    software_timer_init();
    software_timer_set(TIMER_AUTO, 25u); /* rounds up to 3 ticks = 30 ms */
    CHECK(software_timer_remaining_ms(TIMER_AUTO) == 30u, "SW_TIMER: 25ms rounds to 30ms");
    software_timer_run();
    software_timer_run();
    CHECK(software_timer_is_expired(TIMER_AUTO) == 0u, "SW_TIMER: not expired at 20ms");
    software_timer_run();
    CHECK(software_timer_is_expired(TIMER_AUTO) == 1u, "SW_TIMER: expired at 30ms");
    CHECK(software_timer_is_expired(TIMER_AUTO) == 0u, "SW_TIMER: flag cleared on read");

    reset_hw_inputs();
    traffic_init();
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_RED, "TL: init ALL RED");
    traffic_set_pair(TL_RED, TL_GREEN);
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_GREEN, "TL: R1-G2 ok");
    traffic_set_pair(TL_GREEN, TL_GREEN); /* Illegal! */
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_RED, "TL: double-green forced ALL RED");
    CHECK(traffic_get_safety_fault_count() == 1u, "TL: safety fault counted");
    traffic_set(ROAD_1, TL_GREEN);
    traffic_set(ROAD_2, TL_GREEN); /* Illegal incremental! */
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_RED, "TL: incremental double-green blocked");
    CHECK(traffic_get_safety_fault_count() == 2u, "TL: safety fault == 2");
    CHECK(TL_PATTERN_AMBER == 1u && TL_PATTERN_GREEN == 2u, "TL: ACLAB_HCMUT AMBER=01 GREEN=10 mapping");
}

static void test_button_debounce_and_long_press(void) {
    reset_hw_inputs();
    button_init();

    /* 2-tick glitch must NOT trigger press */
    set_btn_raw(BTN_ID_MODE, 1u);
    button_reading();
    button_reading();
    set_btn_raw(BTN_ID_MODE, 0u);
    button_reading();
    CHECK(button_is_pressed(BTN_ID_MODE) == 0u, "BTN: 2-tick bounce rejected");

    /* 3-tick stable press triggers once */
    set_btn_raw(BTN_ID_INC, 1u);
    button_reading();
    button_reading();
    button_reading();
    CHECK(button_is_pressed(BTN_ID_INC) == 1u, "BTN: 3-tick stable press detected");
    CHECK(button_is_pressed(BTN_ID_INC) == 0u, "BTN: flag auto-cleared");

    /* Hold 100 more ticks -> long press + repeat */
    for (uint16_t i = 0u; i < BUTTON_LONG_PRESS_TICKS; i++) {
        button_reading();
    }
    CHECK(button_is_long_pressed(BTN_ID_INC) == 1u, "BTN: long press at 1000ms");
    CHECK(button_is_pressed(BTN_ID_INC) == 1u, "BTN: repeat press at 1000ms");

    for (uint16_t i = 0u; i < BUTTON_REPEAT_TICKS; i++) {
        button_reading();
    }
    CHECK(button_is_pressed(BTN_ID_INC) == 1u, "BTN: auto-repeat at +250ms");
}

static void test_dht20_and_lcd(void) {
    reset_hw_inputs();
    SCH_Init();
    dht20_init();

    uint8_t frame[7];
    make_dht20_frame(frame, 28.5f, 65.2f);
    int16_t tx10 = 0;
    uint16_t hx10 = 0u;
    CHECK(dht20_parse_frame(frame, &tx10, &hx10) == 1u, "DHT20: valid CRC frame parsed");
    CHECK(tx10 == 285 && hx10 == 652, "DHT20: exact 28.5C and 65.2%");

    /* Corrupt CRC */
    frame[6] ^= 0x01u;
    CHECK(dht20_parse_frame(frame, &tx10, &hx10) == 0u, "DHT20: bad CRC rejected");

    /* Busy bit set */
    make_dht20_frame(frame, 25.0f, 50.0f);
    frame[0] = 0x80u;
    frame[6] = calc_crc8(frame, 6u);
    CHECK(dht20_parse_frame(frame, &tx10, &hx10) == 0u, "DHT20: busy frame rejected");

    /* Non-blocking trigger -> 80 ms one-shot read via scheduler */
    make_dht20_frame(mock_dht_rx, 30.2f, 70.4f);
    dht20_task_trigger();
    CHECK(mock_dht_tx_count == 1u, "DHT20: trigger sent 0xAC");
    CHECK(SCH_Get_Task_Count() == 1u, "DHT20: 80ms one-shot scheduled");
    tick_scheduler(7u);
    Dht20Data d;
    dht20_get_data(&d);
    CHECK(d.valid == 0u, "DHT20: not read before 80ms (70ms)");
    tick_scheduler(1u); /* tick 8 = 80ms */
    dht20_get_data(&d);
    CHECK(d.valid == 1u && d.temp_x10 == 302 && d.humi_x10 == 704, "DHT20: decoded at 80ms");
    CHECK(SCH_Get_Task_Count() == 0u, "DHT20: one-shot auto-deleted");

    /* LCD auto-detect 0x3F + shadow cache */
    mock_lcd_addr_ok = 0x3Fu;
    lcd_init();
    CHECK(lcd_get_i2c_addr() == 0x3Fu, "LCD: auto-detected fallback 0x3F");
    mock_lcd_i2c_writes = 0u;
    lcd_write_line(0u, "HELLO WORLD");
    uint32_t w1 = mock_lcd_i2c_writes;
    CHECK(w1 > 0u, "LCD: first write pushes I2C");
    CHECK(strcmp(lcd_get_shadow_line(0u), "HELLO WORLD     ") == 0, "LCD: padded to 16 chars");
    lcd_write_line(0u, "HELLO WORLD");
    CHECK(mock_lcd_i2c_writes == w1, "LCD: identical line skipped (zero extra I2C)");
    mock_lcd_fail_at = mock_lcd_i2c_writes + 12u;
    lcd_write_line(0u, "NEW CONTENT");
    CHECK(strcmp(lcd_get_shadow_line(0u), "HELLO WORLD     ") == 0, "LCD: failed transfer keeps old shadow");
    uint32_t failed_writes = mock_lcd_i2c_writes;
    mock_lcd_fail_at = 0u;
    lcd_write_line(0u, "HELLO WORLD");
    CHECK(mock_lcd_i2c_writes > failed_writes, "LCD: dirty old content is resent after partial failure");
    lcd_write_line(0u, "NEW CONTENT");
    CHECK(strcmp(lcd_get_shadow_line(0u), "NEW CONTENT     ") == 0, "LCD: retry updates shadow after recovery");
    mock_lcd_fail_at = mock_lcd_i2c_writes + 1u;
    lcd_write_line(0u, "RETRY DIRECT");
    CHECK(strcmp(lcd_get_shadow_line(0u), "NEW CONTENT     ") == 0, "LCD: cursor failure keeps old shadow");
    failed_writes = mock_lcd_i2c_writes;
    mock_lcd_fail_at = 0u;
    lcd_write_line(0u, "RETRY DIRECT");
    CHECK(mock_lcd_i2c_writes > failed_writes && strcmp(lcd_get_shadow_line(0u), "RETRY DIRECT    ") == 0,
          "LCD: direct retry sends line and updates shadow");

    /* LCD auto-detect 0x21 (OhStem PCF8574) */
    mock_lcd_addr_ok = 0x21u;
    lcd_init();
    CHECK(lcd_get_i2c_addr() == 0x21u, "LCD: auto-detected OhStem 0x21");
    mock_lcd_i2c_writes = 0u;
    lcd_write_line(0u, "OHSTEM 0X21 OK");
    CHECK(mock_lcd_i2c_writes > 0u && strcmp(lcd_get_shadow_line(0u), "OHSTEM 0X21 OK  ") == 0,
          "LCD: write succeeds on OhStem 0x21");
}

static void press_button_ticks(ButtonId id, uint32_t hold_ticks) {
    set_btn_raw(id, 1u);
    tick_scheduler(hold_ticks);
    set_btn_raw(id, 0u);
    tick_scheduler(4u);
}

static void test_full_system_integration(void) {
    reset_hw_inputs();
    mock_lcd_addr_ok = 0x27u;
    make_dht20_frame(mock_dht_rx, 27.6f, 61.5f);

    SCH_Init();
    software_timer_init();
    button_init();
    traffic_init();
    dht20_init();
    lcd_init();
    system_init_state();

    (void)SCH_Add_Task(software_timer_run,     0u,   1u);
    (void)SCH_Add_Task(button_reading,         0u,   1u);
    (void)SCH_Add_Task(fsm_system_run,         1u,   1u);
    (void)SCH_Add_Task(fsm_display_run,        2u,  20u);
    (void)SCH_Add_Task(dht20_task_trigger,     5u, 200u);
    (void)SCH_Add_Task(traffic_heartbeat_task, 0u,  50u);

    /* 1. Startup in AUTOMATIC: R1=RED (5s), R2=GREEN (3s) */
    CHECK(g_sys.mode == MODE_AUTOMATIC && g_sys.auto_state == AUTO_RED1_GREEN2, "INT: start AUTO R1-G2");
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_GREEN, "INT: lights R1-G2");

    /* Run 302 ticks (300 ticks for 3.00s timer + 2 ticks for 1-tick fsm_system_run offset) */
    tick_scheduler(302u);
    CHECK(g_sys.auto_state == AUTO_RED1_AMBER2, "INT: R1-A2 after 3s");
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_AMBER, "INT: lights R1-A2");

    /* Run 201 ticks (2.00s + 1 tick scheduler dispatch) -> transitions to GREEN1-RED2 */
    tick_scheduler(201u);
    CHECK(g_sys.auto_state == AUTO_GREEN1_RED2, "INT: G1-R2 after +2s");
    CHECK(traffic_get(ROAD_1) == TL_GREEN && traffic_get(ROAD_2) == TL_RED, "INT: lights G1-R2");

    /* Run 301 ticks (3.00s + 1 tick) -> transitions to AMBER1-RED2 */
    tick_scheduler(301u);
    CHECK(g_sys.auto_state == AUTO_AMBER1_RED2, "INT: A1-R2 after +3s");

    /* Verify LCD has live DHT20 temperature & humidity */
    CHECK(strstr(lcd_get_shadow_line(1u), "27.6C") != NULL &&
          strstr(lcd_get_shadow_line(1u), "61.5%") != NULL, "INT: LCD displays DHT20 27.6C 61.5%");

    /* Run 201 ticks (2.00s + 1 tick) -> wraps back to R1-G2 */
    tick_scheduler(201u);
    CHECK(g_sys.auto_state == AUTO_RED1_GREEN2, "INT: full 10s cycle wraps to R1-G2");

    /* 2. Switch AUTO -> MANUAL mid-green: MUST force safe ALL RED */
    press_button_ticks(BTN_ID_MODE, 4u);
    CHECK(g_sys.mode == MODE_MANUAL && g_sys.manual_state == MAN_ALL_RED, "INT: AUTO->MANUAL enters ALL RED");
    CHECK(traffic_get(ROAD_1) == TL_RED && traffic_get(ROAD_2) == TL_RED, "INT: safe ALL RED lights");

    /* Step manual phases safely via BTN_2 (INC): ALL_RED -> R1G2 -> R1A2 -> G1R2 -> A1R2 */
    press_button_ticks(BTN_ID_INC, 4u);
    CHECK(g_sys.manual_state == MAN_RED1_GREEN2 && traffic_get(ROAD_2) == TL_GREEN, "INT: MAN R1-G2");
    press_button_ticks(BTN_ID_INC, 4u);
    CHECK(g_sys.manual_state == MAN_RED1_AMBER2 && traffic_get(ROAD_2) == TL_AMBER, "INT: MAN R1-A2");
    press_button_ticks(BTN_ID_INC, 4u);
    CHECK(g_sys.manual_state == MAN_GREEN1_RED2 && traffic_get(ROAD_1) == TL_GREEN, "INT: MAN G1-R2");

    /* Emergency stop BTN_4 (SET) -> ALL RED */
    press_button_ticks(BTN_ID_SET, 4u);
    CHECK(g_sys.manual_state == MAN_ALL_RED && traffic_get(ROAD_1) == TL_RED, "INT: MAN BTN_4 -> ALL RED");

    /* Toggle Amber Blink BTN_3 (DEC) */
    press_button_ticks(BTN_ID_DEC, 4u);
    CHECK(g_sys.manual_state == MAN_ALL_AMBER_BLINK, "INT: MAN BTN_3 -> AMBER BLINK");

    /* 3. Switch MANUAL -> TUNING */
    press_button_ticks(BTN_ID_MODE, 4u);
    CHECK(g_sys.mode == MODE_TUNING && g_sys.tuning_state == TUNE_RED, "INT: MANUAL->TUNING TUNE_RED");
    CHECK(g_sys.edit_red == 5u && g_sys.edit_green == 3u && g_sys.edit_amber == 2u, "INT: cloned defaults");

    /* First test INVALID edit: set RED=7 while G=3, A=2 (7 != 5) */
    press_button_ticks(BTN_ID_INC, 4u); /* edit_red = 6 */
    press_button_ticks(BTN_ID_INC, 4u); /* edit_red = 7 */
    press_button_ticks(BTN_ID_SET, 4u); /* -> TUNE_GREEN */
    press_button_ticks(BTN_ID_SET, 4u); /* -> TUNE_AMBER */
    press_button_ticks(BTN_ID_SET, 4u); /* validate 7 == 3+2 -> FAIL! */
    CHECK(g_sys.mode == MODE_TUNING && g_sys.tuning_state == TUNE_RED, "INT: invalid R!=G+A stays in TUNING");
    CHECK(g_sys.toast_active == 1u && strstr(g_sys.toast_msg, "ERR") != NULL, "INT: ERR toast active");
    CHECK(g_sys.time_red == 5u && g_sys.time_green == 3u && g_sys.time_amber == 2u, "INT: old timings untouched");

    /* Now fix to VALID edit: R=8, G=5, A=3 (8 == 5+3) */
    press_button_ticks(BTN_ID_INC, 4u); /* edit_red = 8 */
    press_button_ticks(BTN_ID_SET, 4u); /* -> TUNE_GREEN (3) */
    press_button_ticks(BTN_ID_INC, 4u); /* 4 */
    press_button_ticks(BTN_ID_INC, 4u); /* 5 */
    press_button_ticks(BTN_ID_SET, 4u); /* -> TUNE_AMBER (2) */
    press_button_ticks(BTN_ID_INC, 4u); /* 3 */
    press_button_ticks(BTN_ID_SET, 4u); /* validate 8 == 5+3 -> SAVE! */
    CHECK(g_sys.mode == MODE_AUTOMATIC, "INT: valid edit returns to AUTOMATIC");
    CHECK(g_sys.time_red == 8u && g_sys.time_green == 5u && g_sys.time_amber == 3u, "INT: new timings committed");
    CHECK(g_sys.toast_active == 1u && strstr(g_sys.toast_msg, "SAVED") != NULL, "INT: SAVED toast shown");

    /* Verify one-shot toast clears after 1500 ms (150 ticks) */
    tick_scheduler(160u);
    CHECK(g_sys.toast_active == 0u, "INT: one-shot toast cleared after 1500ms");

    /* Verify new 5s green duration: at 3.5s should STILL be RED1_GREEN2; at +2.0s should be AMBER2 */
    tick_scheduler(190u); /* total 350 ticks = 3.5s */
    CHECK(g_sys.auto_state == AUTO_RED1_GREEN2, "INT: still R1-G2 at 3.5s with new G=5s");
    tick_scheduler(200u); /* total 550 ticks = 5.5s */
    CHECK(g_sys.auto_state == AUTO_RED1_AMBER2, "INT: transitions to R1-A2 after 5.0s");

    /* 4. TUNING cancel via BTN_1 discards unsaved edits */
    press_button_ticks(BTN_ID_MODE, 4u); /* AUTO -> MANUAL */
    press_button_ticks(BTN_ID_MODE, 4u); /* MANUAL -> TUNING */
    press_button_ticks(BTN_ID_INC, 4u);  /* edit_red = 9 (unsaved) */
    press_button_ticks(BTN_ID_MODE, 4u); /* cancel -> AUTO */
    CHECK(g_sys.mode == MODE_AUTOMATIC && g_sys.time_red == 8u, "INT: cancel preserves R=8");

    /* Zero safety faults occurred during entire full-system run */
    CHECK(traffic_get_safety_fault_count() == 0u, "INT: zero double-green safety violations");
}

int main(void) {
    test_scheduler();
    test_software_timer_and_traffic();
    test_button_debounce_and_long_press();
    test_dht20_and_lcd();
    test_full_system_integration();

    printf("=== HOST TEST SUMMARY: %d PASS, %d FAIL ===\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
