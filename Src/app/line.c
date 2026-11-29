/* src/app/line.c */
#include "app/line.h"
#include "drivers/adc.h"
#include <stdbool.h>

/* 12-bit STM32 ADC (0..4095): White border reflects IR -> low voltage (< 1200) */
#define LINE_WHITE_THRESHOLD (1200U)

void line_init(void)
{
    adc_init();
}

line_e line_get(void)
{
    adc_channel_values_t v;
    adc_get_channel_values(v);
    bool fl = v[0] < LINE_WHITE_THRESHOLD;
    bool fr = v[1] < LINE_WHITE_THRESHOLD;
    bool bl = v[2] < LINE_WHITE_THRESHOLD;
    bool br = v[3] < LINE_WHITE_THRESHOLD;

    if (fl && fr) {
        return LINE_FRONT;
    }
    if (bl && br) {
        return LINE_BACK;
    }
    if (fl && bl) {
        return LINE_LEFT;
    }
    if (fr && br) {
        return LINE_RIGHT;
    }
    if (fl) {
        return LINE_FRONT_LEFT;
    }
    if (fr) {
        return LINE_FRONT_RIGHT;
    }
    if (bl) {
        return LINE_BACK_LEFT;
    }
    if (br) {
        return LINE_BACK_RIGHT;
    }
    return LINE_NONE;
}
