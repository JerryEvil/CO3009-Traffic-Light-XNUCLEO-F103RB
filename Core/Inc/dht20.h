/* dht20.h - Non-blocking I2C DHT20 sensor driver */
#ifndef DHT20_H
#define DHT20_H

#include <stdint.h>

typedef struct {
    int16_t  temp_x10;      /* Temperature in 0.1 C (e.g., 285 = 28.5 C) */
    uint16_t humi_x10;      /* Relative humidity in 0.1 % (e.g., 652 = 65.2 %) */
    uint8_t  valid;         /* 1 when at least one valid CRC-checked frame was decoded */
    uint8_t  error;         /* 1 if last read failed I2C / busy / CRC */
} Dht20Data;

void    dht20_init(void);
void    dht20_task_trigger(void);       /* Periodic task (2000 ms): triggers measurement + 80 ms one-shot */
void    dht20_task_read_oneshot(void);  /* One-shot task (80 ms delay, period=0): reads 7 bytes */
void    dht20_get_data(Dht20Data *out);

/* Pure frame parser (CRC-8 + 20-bit conversion), exposed for unit testing. */
uint8_t dht20_parse_frame(const uint8_t raw[7], int16_t *temp_x10, uint16_t *humi_x10);

#endif /* DHT20_H */
