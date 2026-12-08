/* fsm_display.c - Format status and sensor data for 16x2 LCD */
#include "fsm_display.h"
#include "global.h"
#include "traffic_light.h"
#include "dht20.h"
#include "lcd.h"
#include <stdio.h>

static void format_line0(char out[17]) {
    char tmp[32];
    if (g_sys.toast_active != 0u) {
        snprintf(tmp, sizeof(tmp), "%-16.16s", g_sys.toast_msg);
        snprintf(out, 17, "%.16s", tmp);
        return;
    }

    switch (g_sys.mode) {
        case MODE_AUTOMATIC: {
            char c1 = traffic_color_char(traffic_get(ROAD_1));
            char c2 = traffic_color_char(traffic_get(ROAD_2));
            unsigned r1 = (unsigned)(g_sys.countdown_r1 % 100u);
            unsigned r2 = (unsigned)(g_sys.countdown_r2 % 100u);
            snprintf(tmp, sizeof(tmp), "A %c1:%02u %c2:%02u   ", c1, r1, c2, r2);
            break;
        }
        case MODE_MANUAL: {
            const char *label = "ALL RED";
            switch (g_sys.manual_state) {
                case MAN_RED1_GREEN2:     label = "R1-G2"; break;
                case MAN_RED1_AMBER2:     label = "R1-A2"; break;
                case MAN_GREEN1_RED2:     label = "G1-R2"; break;
                case MAN_AMBER1_RED2:     label = "A1-R2"; break;
                case MAN_ALL_AMBER_BLINK: label = "AMBER BLINK"; break;
                case MAN_ALL_RED:
                default:                  label = "ALL RED"; break;
            }
            snprintf(tmp, sizeof(tmp), "MAN: %-11.11s", label);
            break;
        }
        case MODE_TUNING: {
            const char *tag = "RED";
            unsigned val = (unsigned)(g_sys.edit_red % 100u);
            if (g_sys.tuning_state == TUNE_GREEN) {
                tag = "GRN";
                val = (unsigned)(g_sys.edit_green % 100u);
            } else if (g_sys.tuning_state == TUNE_AMBER) {
                tag = "AMB";
                val = (unsigned)(g_sys.edit_amber % 100u);
            }
            snprintf(tmp, sizeof(tmp), "TUNE %s:  %02us  ", tag, val);
            break;
        }
        default:
            snprintf(tmp, sizeof(tmp), "SYSTEM INIT     ");
            break;
    }
    snprintf(out, 17, "%.16s", tmp);
}

static void format_line1(char out[17]) {
    char tmp[32];
    if (g_sys.mode == MODE_TUNING) {
        const char *ok_tag = global_validate_timings(
            g_sys.edit_red, g_sys.edit_green, g_sys.edit_amber) ? "OK" : "! ";
        snprintf(tmp, sizeof(tmp), "R:%02u G:%02u A:%02u%s",
                 (unsigned)(g_sys.edit_red % 100u),
                 (unsigned)(g_sys.edit_green % 100u),
                 (unsigned)(g_sys.edit_amber % 100u),
                 ok_tag);
        snprintf(out, 17, "%.16s", tmp);
        return;
    }

    Dht20Data env;
    dht20_get_data(&env);
    if (env.valid != 0u) {
        int t = env.temp_x10;
        int neg = (t < 0);
        int t_abs = neg ? -t : t;
        int t_int = t_abs / 10;
        int t_dec = t_abs % 10;
        unsigned h_int = (unsigned)(env.humi_x10 / 10u);
        unsigned h_dec = (unsigned)(env.humi_x10 % 10u);
        if (neg) {
            snprintf(tmp, sizeof(tmp), "T:-%2d.%1dC H:%2u.%1u%%", t_int, t_dec, h_int, h_dec);
        } else {
            snprintf(tmp, sizeof(tmp), "T:%2d.%1dC  H:%2u.%1u%%", t_int, t_dec, h_int, h_dec);
        }
    } else if (env.error != 0u) {
        snprintf(tmp, sizeof(tmp), "DHT20: I2C ERR  ");
    } else {
        snprintf(tmp, sizeof(tmp), "DHT20: WAIT...  ");
    }
    snprintf(out, 17, "%.16s", tmp);
}

void fsm_display_run(void) {
    char line0[17];
    char line1[17];
    format_line0(line0);
    format_line1(line1);
    lcd_write_line(0u, line0);
    lcd_write_line(1u, line1);
}
