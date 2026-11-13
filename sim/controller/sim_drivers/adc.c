// Simulated ADC: the four TCRT5000 line sensors as 12-bit ADC values
#include "drivers/adc.h"
#include <stdbool.h>
#include "controller/voltage_lines.h"
#include "microcontroller_c_bindings.h"

// Same meaning as on the robot: white border reads low, black dohyo reads high.
// Keep these on each side of LINE_WHITE_THRESHOLD in Src/app/line.c
#define ADC_VALUE_WHITE (300U)
#define ADC_VALUE_BLACK (3000U)

// Order must match line.c: front left, front right, back left, back right
static const int line_detector_lines[ADC_CHANNEL_COUNT] = {
    VOLTAGE_FRONT_LEFT_LINE_DETECTOR,
    VOLTAGE_FRONT_RIGHT_LINE_DETECTOR,
    VOLTAGE_BACK_LEFT_LINE_DETECTOR,
    VOLTAGE_BACK_RIGHT_LINE_DETECTOR,
};

void adc_init(void)
{
}

void adc_get_channel_values(adc_channel_values_t values)
{
    for (uint8_t i = 0; i < ADC_CHANNEL_COUNT; i++) {
        // The simulated line detector outputs a voltage > 0 when it is above the line
        const bool line_detected = get_voltage(line_detector_lines[i]) > 0.0f;
        values[i] = line_detected ? ADC_VALUE_WHITE : ADC_VALUE_BLACK;
    }
}
