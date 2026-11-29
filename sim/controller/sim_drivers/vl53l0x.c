// Simulated VL53L0X: three range sensors (front, left, right)
#include "drivers/vl53l0x.h"
#include "controller/voltage_lines.h"
#include "microcontroller_c_bindings.h"

// The simulated sensor outputs 0.0-1.0 for 0 to max range (0.75 m in NsumoScene.cpp)
#define VOLTAGE_TO_RANGE_MM (750.0f)
// At (or very near) full scale the sensor sees nothing
#define VOLTAGE_NOTHING_DETECTED (0.999f)

static uint16_t read_range_mm(int voltage_line)
{
    const float voltage = get_voltage(voltage_line);
    if (voltage >= VOLTAGE_NOTHING_DETECTED) {
        // Same value the real driver reports when nothing is in range
        return VL53L0X_OUT_OF_RANGE;
    }
    return (uint16_t)(voltage * VOLTAGE_TO_RANGE_MM);
}

bool vl53l0x_init(void)
{
    return true;
}

bool vl53l0x_read_range_single(vl53l0x_idx_e idx, uint16_t *range_mm)
{
    switch (idx) {
    case VL53L0X_IDX_FRONT:
        *range_mm = read_range_mm(VOLTAGE_FRONT_RANGE_SENSOR);
        return true;
    case VL53L0X_IDX_LEFT:
        *range_mm = read_range_mm(VOLTAGE_LEFT_RANGE_SENSOR);
        return true;
    case VL53L0X_IDX_RIGHT:
        *range_mm = read_range_mm(VOLTAGE_RIGHT_RANGE_SENSOR);
        return true;
    case VL53L0X_COUNT:
        break;
    }
    return false;
}

bool vl53l0x_read_range_multiple(vl53l0x_ranges_t ranges, bool *fresh_values)
{
    ranges[VL53L0X_IDX_FRONT] = read_range_mm(VOLTAGE_FRONT_RANGE_SENSOR);
    ranges[VL53L0X_IDX_LEFT] = read_range_mm(VOLTAGE_LEFT_RANGE_SENSOR);
    ranges[VL53L0X_IDX_RIGHT] = read_range_mm(VOLTAGE_RIGHT_RANGE_SENSOR);
    *fresh_values = true;
    return true;
}
