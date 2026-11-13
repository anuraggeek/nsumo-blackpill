/* src/drivers/vl53l0x.c */
#include "vl53l0x.h"
#include "i2c.h"
#include "io.h"
#include "mcu_init.h"

static const struct {
    io_e xshut_io;
    uint8_t i2c_addr;
} sensor_cfg[VL53L0X_COUNT] = {
    [VL53L0X_IDX_FRONT] = { IO_XSHUT_FRONT, 0x30U },
    [VL53L0X_IDX_LEFT]  = { IO_XSHUT_LEFT,  0x31U },
    [VL53L0X_IDX_RIGHT] = { IO_XSHUT_RIGHT, 0x32U },
};

bool vl53l0x_init(void) {
    /* 1. Pull all XSHUT pins LOW to hard-reset every sensor and free the I2C bus */
    for (int i = 0; i < VL53L0X_COUNT; i++) {
        io_set_out(sensor_cfg[i].xshut_io, IO_OUT_LOW);
    }
    busy_wait_ms(5);
    i2c_init();

    /* 2. Wake sensors one by one and assign unique 7-bit I2C addresses */
    for (int i = 0; i < VL53L0X_COUNT; i++) {
        io_set_out(sensor_cfg[i].xshut_io, IO_OUT_HIGH);
        busy_wait_ms(5);
        i2c_set_slave_address(0x29U); /* Default VL53L0X boot address */
        if (!i2c_write_reg8(0x88U, 0x00U)) { return false; }
        if (!i2c_write_reg8(0x8AU, sensor_cfg[i].i2c_addr & 0x7FU)) { return false; }
        i2c_set_slave_address(sensor_cfg[i].i2c_addr);
        uint8_t model_id = 0;
        if (!i2c_read_reg8(0xC0U, &model_id) || model_id != 0xEEU) { return false; } /* Expect 0xEE */
        /* Trigger first single-shot measurement */
        i2c_write_reg8(0x00U, 0x01U);
    }
    return true;
}

bool vl53l0x_read_range_single(vl53l0x_idx_e idx, uint16_t *range_mm) {
    i2c_set_slave_address(sensor_cfg[idx].i2c_addr);
    uint8_t status = 0;
    if (!i2c_read_reg8(0x13U, &status)) { return false; }
    if ((status & 0x07U) == 0U) { return false; } /* Measurement still in progress */
    if (!i2c_read_reg16(0x14U + 10U, range_mm)) { return false; }
    i2c_write_reg8(0x0BU, 0x01U); /* Clear interrupt */
    i2c_write_reg8(0x00U, 0x01U); /* Immediately kick off next non-blocking measurement */
    if (*range_mm > 2000U || *range_mm <= 20U) { *range_mm = VL53L0X_OUT_OF_RANGE; }
    return true;
}

bool vl53l0x_read_range_multiple(vl53l0x_ranges_t ranges, bool *fresh_values) {
    static vl53l0x_ranges_t cached = { VL53L0X_OUT_OF_RANGE, VL53L0X_OUT_OF_RANGE, VL53L0X_OUT_OF_RANGE };
    *fresh_values = false;
    for (int i = 0; i < VL53L0X_COUNT; i++) {
        uint16_t r;
        if (vl53l0x_read_range_single((vl53l0x_idx_e)i, &r)) {
            cached[i] = r;
            *fresh_values = true;
        }
        ranges[i] = cached[i];
    }
    return true;
}
