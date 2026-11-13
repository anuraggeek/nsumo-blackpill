#ifndef VOLTAGE_LINES_H
#define VOLTAGE_LINES_H

// How the simulated drivers are "wired" to the simulated robot.
// Must match the assignment in scenes/NsumoScene.cpp
typedef enum {
    VOLTAGE_LEFT_MOTOR = 0,
    VOLTAGE_RIGHT_MOTOR = 1,
    VOLTAGE_FRONT_LEFT_LINE_DETECTOR = 2,
    VOLTAGE_FRONT_RIGHT_LINE_DETECTOR = 3,
    VOLTAGE_BACK_LEFT_LINE_DETECTOR = 4,
    VOLTAGE_BACK_RIGHT_LINE_DETECTOR = 5,
    VOLTAGE_LEFT_RANGE_SENSOR = 6,
    VOLTAGE_FRONT_RANGE_SENSOR = 7,
    VOLTAGE_RIGHT_RANGE_SENSOR = 8,
} voltage_idx_e;

#endif // VOLTAGE_LINES_H
