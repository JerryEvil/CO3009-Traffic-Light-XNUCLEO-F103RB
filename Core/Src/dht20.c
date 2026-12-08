/* dht20.c - Non-blocking DHT20 I2C sensor driver */
#include "dht20.h"
#include "main.h"
#include "hw_config.h"
#include "scheduler.h"

#define DHT20_ADDR_HAL      ((uint16_t)(DHT20_I2C_ADDR_7BIT << 1u))
#define DHT20_READ_DELAY_TICKS  8u  /* 8 * 10 ms = 80 ms per datasheet >= 80 ms */

static Dht20Data s_data = { 0, 0u, 0u, 0u };
static uint32_t  s_pending_read_id = NO_TASK_ID;

static uint8_t crc8_dht20(const uint8_t *buf, uint8_t len) {
    uint8_t crc = 0xFFu;
    for (uint8_t i = 0u; i < len; i++) {
        crc ^= buf[i];
        for (uint8_t b = 0u; b < 8u; b++) {
            if ((crc & 0x80u) != 0u) {
                crc = (uint8_t)((crc << 1u) ^ 0x31u);
            } else {
                crc = (uint8_t)(crc << 1u);
            }
        }
    }
    return crc;
}

uint8_t dht20_parse_frame(const uint8_t raw[7], int16_t *temp_x10, uint16_t *humi_x10) {
    if (raw == NULL || temp_x10 == NULL || humi_x10 == NULL) {
        return 0u;
    }
    /* Bit 7 == 1 indicates sensor is still busy measuring. */
    if ((raw[0] & 0x80u) != 0u) {
        return 0u;
    }
    if (crc8_dht20(raw, 6u) != raw[6]) {
        return 0u;
    }

    uint32_t raw_humi = ((uint32_t)raw[1] << 12u) |
                        ((uint32_t)raw[2] << 4u) |
                        ((uint32_t)(raw[3] >> 4u) & 0x0Fu);

    uint32_t raw_temp = ((uint32_t)(raw[3] & 0x0Fu) << 16u) |
                        ((uint32_t)raw[4] << 8u) |
                        (uint32_t)raw[5];

    /* RH (%) = raw_humi / 2^20 * 100  -> tenths: (raw_humi * 1000) / 1048576 */
    uint64_t humi_tenths = ((uint64_t)raw_humi * 1000ULL + 524288ULL) >> 20u;
    if (humi_tenths > 1000ULL) {
        humi_tenths = 1000ULL;
    }

    /* T (C) = raw_temp / 2^20 * 200 - 50 -> tenths: (raw_temp * 2000) / 1048576 - 500 */
    int64_t temp_tenths = (int64_t)(((uint64_t)raw_temp * 2000ULL + 524288ULL) >> 20u) - 500LL;

    *humi_x10 = (uint16_t)humi_tenths;
    *temp_x10 = (int16_t)temp_tenths;
    return 1u;
}

static void dht20_soft_reset_register(uint8_t reg) {
    uint8_t cmd_read[3] = { reg, 0x00u, 0x00u };
    uint8_t regs[3] = { 0u, 0u, 0u };
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR_HAL, cmd_read, 3u, 20u) != HAL_OK) {
        return;
    }
    HAL_Delay(5u);
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR_HAL, regs, 3u, 20u) != HAL_OK) {
        return;
    }
    HAL_Delay(10u);
    uint8_t cmd_write[3] = { (uint8_t)(0xB0u | reg), regs[1], regs[2] };
    (void)HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR_HAL, cmd_write, 3u, 20u);
}

void dht20_init(void) {
    s_data.temp_x10 = 0;
    s_data.humi_x10 = 0u;
    s_data.valid = 0u;
    s_data.error = 0u;
    s_pending_read_id = NO_TASK_ID;

    uint8_t status_cmd = 0x71u;
    uint8_t status = 0u;
    HAL_Delay(100u); /* Startup power-on stabilization before scheduler runs */
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR_HAL, &status_cmd, 1u, 20u) == HAL_OK &&
        HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR_HAL, &status, 1u, 20u) == HAL_OK) {
        if ((status & 0x18u) != 0x18u) {
            dht20_soft_reset_register(0x1Bu);
            dht20_soft_reset_register(0x1Cu);
            dht20_soft_reset_register(0x1Eu);
        }
    }
}

void dht20_task_trigger(void) {
    if (s_pending_read_id != NO_TASK_ID) {
        return; /* Measurement already in flight */
    }
    uint8_t trig_cmd[3] = { 0xACu, 0x33u, 0x00u };
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR_HAL, trig_cmd, 3u, 15u) != HAL_OK) {
        s_data.error = 1u;
        return;
    }
    /* Non-blocking wait: schedule one-shot read 80 ms later (PERIOD = 0). */
    s_pending_read_id = SCH_Add_Task(dht20_task_read_oneshot, DHT20_READ_DELAY_TICKS, 0u);
}

void dht20_task_read_oneshot(void) {
    uint8_t raw[7] = { 0u };
    s_pending_read_id = NO_TASK_ID;

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR_HAL, raw, 7u, 15u) != HAL_OK) {
        s_data.error = 1u;
        return;
    }

    int16_t t = 0;
    uint16_t h = 0u;
    if (dht20_parse_frame(raw, &t, &h) != 0u) {
        s_data.temp_x10 = t;
        s_data.humi_x10 = h;
        s_data.valid = 1u;
        s_data.error = 0u;
    } else {
        s_data.error = 1u;
    }
}

void dht20_get_data(Dht20Data *out) {
    if (out != NULL) {
        *out = s_data;
    }
}
