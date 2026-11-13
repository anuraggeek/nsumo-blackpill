// Simulated TB6612FNG: converts mode + duty cycle into a motor voltage
#include "drivers/tb6612fng.h"
#include "controller/voltage_lines.h"
#include "microcontroller_c_bindings.h"

// One 18650 cell (4.2 V fully charged) minus the loss in the motor driver
#define VOLTAGE_BATTERY_FULL_CHARGE (4.2f)
#define LOSS_FACTOR (0.938f)
#define MAX_VOLTAGE (LOSS_FACTOR * VOLTAGE_BATTERY_FULL_CHARGE)

static uint8_t duty_cycles[2] = { 0, 0 };
static tb6612fng_mode_e modes[2] = { TB6612FNG_MODE_STOP, TB6612FNG_MODE_STOP };

static void update_voltage(tb6612fng_e side)
{
    const float voltage = ((float)duty_cycles[side] / 100.0f) * MAX_VOLTAGE;
    const int line = (side == TB6612FNG_LEFT) ? VOLTAGE_LEFT_MOTOR : VOLTAGE_RIGHT_MOTOR;
    switch (modes[side]) {
    case TB6612FNG_MODE_STOP:
        set_voltage(line, 0.0f);
        break;
    case TB6612FNG_MODE_FORWARD:
        set_voltage(line, voltage);
        break;
    case TB6612FNG_MODE_REVERSE:
        set_voltage(line, -voltage);
        break;
    }
}

void tb6612fng_init(void)
{
    tb6612fng_stop();
}

void tb6612fng_set_mode(tb6612fng_e side, tb6612fng_mode_e mode)
{
    modes[side] = mode;
    update_voltage(side);
}

void tb6612fng_set_pwm(tb6612fng_e side, uint8_t duty_cycle)
{
    duty_cycles[side] = (duty_cycle > 100U) ? 100U : duty_cycle;
    update_voltage(side);
}

void tb6612fng_stop(void)
{
    tb6612fng_set_pwm(TB6612FNG_LEFT, 0);
    tb6612fng_set_pwm(TB6612FNG_RIGHT, 0);
    tb6612fng_set_mode(TB6612FNG_LEFT, TB6612FNG_MODE_STOP);
    tb6612fng_set_mode(TB6612FNG_RIGHT, TB6612FNG_MODE_STOP);
}
