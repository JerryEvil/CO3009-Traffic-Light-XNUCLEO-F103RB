/* lcd.h - PCF8574 I2C 16x2 LCD driver */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>

void        lcd_init(void);
void        lcd_clear(void);
void        lcd_set_cursor(uint8_t row, uint8_t col);
void        lcd_write_line(uint8_t row, const char *text);
const char *lcd_get_shadow_line(uint8_t row);
uint8_t     lcd_get_i2c_addr(void);

#endif /* LCD_H */
