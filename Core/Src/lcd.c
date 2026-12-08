/* lcd.c - PCF8574 I2C 16x2 LCD driver with shadow line cache */
#include "lcd.h"
#include "main.h"
#include "hw_config.h"
#include <string.h>

#define LCD_BACKLIGHT   0x08u
#define LCD_ENABLE_BIT  0x04u
#define LCD_RS_BIT      0x01u

static uint8_t s_lcd_addr_7bit = LCD_I2C_ADDR_PRIMARY;
static char    s_shadow[2][17];
static uint8_t s_dirty[2] = {1u, 1u};

static void lcd_short_delay(void) {
    for (volatile uint32_t i = 0u; i < 600u; i++) {
        /* ~50-100 us busy wait at 8-64 MHz for HD44780 EN pulse */
    }
}

static uint8_t lcd_i2c_write_byte(uint8_t data) {
    uint8_t payload = (uint8_t)(data | LCD_BACKLIGHT);
    return (uint8_t)(HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(s_lcd_addr_7bit << 1u), &payload, 1u, 10u) == HAL_OK);
}

static uint8_t lcd_pulse_enable(uint8_t data) {
    uint8_t ok = lcd_i2c_write_byte((uint8_t)(data | LCD_ENABLE_BIT));
    lcd_short_delay();
    ok &= lcd_i2c_write_byte((uint8_t)(data & (uint8_t)(~LCD_ENABLE_BIT)));
    lcd_short_delay();
    return ok;
}

static uint8_t lcd_send_nibble(uint8_t nibble_hi, uint8_t mode_rs) {
    uint8_t val = (uint8_t)((nibble_hi & 0xF0u) | mode_rs);
    uint8_t ok = lcd_i2c_write_byte(val);
    ok &= lcd_pulse_enable(val);
    return ok;
}

static uint8_t lcd_send_byte(uint8_t byte_val, uint8_t mode_rs) {
    uint8_t ok = lcd_send_nibble((uint8_t)(byte_val & 0xF0u), mode_rs);
    ok &= lcd_send_nibble((uint8_t)((byte_val << 4u) & 0xF0u), mode_rs);
    return ok;
}

static uint8_t lcd_send_cmd(uint8_t cmd) {
    return lcd_send_byte(cmd, 0u);
}

static uint8_t lcd_send_data(uint8_t ch) {
    return lcd_send_byte(ch, LCD_RS_BIT);
}

void lcd_init(void) {
    if (LCD_I2C_ADDR_OVERRIDE != 0u) {
        s_lcd_addr_7bit = LCD_I2C_ADDR_OVERRIDE;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(LCD_I2C_ADDR_PRIMARY << 1u), 1u, 10u) == HAL_OK) {
        s_lcd_addr_7bit = LCD_I2C_ADDR_PRIMARY;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(LCD_I2C_ADDR_ALT << 1u), 1u, 10u) == HAL_OK) {
        s_lcd_addr_7bit = LCD_I2C_ADDR_ALT;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(LCD_I2C_ADDR_OHSTEM << 1u), 1u, 10u) == HAL_OK) {
        s_lcd_addr_7bit = LCD_I2C_ADDR_OHSTEM;
    } else {
        s_lcd_addr_7bit = LCD_I2C_ADDR_PRIMARY;
    }

    /* Startup-only HD44780 4-bit initialization before scheduler runs. */
    HAL_Delay(50u);
    lcd_send_nibble(0x30u, 0u);
    HAL_Delay(5u);
    lcd_send_nibble(0x30u, 0u);
    HAL_Delay(1u);
    lcd_send_nibble(0x30u, 0u);
    HAL_Delay(1u);
    lcd_send_nibble(0x20u, 0u);
    HAL_Delay(1u);

    lcd_send_cmd(0x28u); /* 4-bit, 2 lines, 5x8 */
    lcd_send_cmd(0x0Cu); /* Display ON, cursor OFF */
    lcd_send_cmd(0x06u); /* Increment cursor */
    lcd_clear();
}

void lcd_clear(void) {
    uint8_t ok = lcd_send_cmd(0x01u);
    for (uint8_t r = 0u; r < 2u; r++) {
        if (ok != 0u) {
            memset(s_shadow[r], ' ', 16u);
            s_shadow[r][16] = '\0';
        }
        s_dirty[r] = (uint8_t)(ok == 0u);
    }
}

static uint8_t lcd_set_cursor_checked(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0u) ? (uint8_t)(0x80u + (col & 0x0Fu))
                               : (uint8_t)(0xC0u + (col & 0x0Fu));
    return lcd_send_cmd(addr);
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    (void)lcd_set_cursor_checked(row, col);
}

void lcd_write_line(uint8_t row, const char *text) {
    if (row > 1u || text == NULL) {
        return;
    }
    char formatted[17];
    size_t len = strlen(text);
    for (uint8_t i = 0u; i < 16u; i++) {
        formatted[i] = (i < len && text[i] != '\0') ? text[i] : ' ';
    }
    formatted[16] = '\0';

    if (s_dirty[row] == 0u && memcmp(s_shadow[row], formatted, 16u) == 0) {
        return; /* Skip unchanged lines to prevent flicker and reduce I2C load */
    }
    uint8_t ok = lcd_set_cursor_checked(row, 0u);
    for (uint8_t i = 0u; i < 16u; i++) {
        ok &= lcd_send_data((uint8_t)formatted[i]);
    }
    if (ok != 0u) memcpy(s_shadow[row], formatted, 17u);
    s_dirty[row] = (uint8_t)(ok == 0u);
}

const char *lcd_get_shadow_line(uint8_t row) {
    if (row > 1u) {
        return "";
    }
    return s_shadow[row];
}

uint8_t lcd_get_i2c_addr(void) {
    return s_lcd_addr_7bit;
}
