# Hardware

## Bill of materials

| Qty | Part | Role |
|---:|---|---|
| 1 | STM32F401CCU6 "Black Pill" | MCU, Cortex-M4F @ 84 MHz, 256 KB flash, 64 KB RAM |
| 1 | TB6612FNG breakout | Dual H-bridge motor driver |
| 2 | N20 6 V 400 RPM gear motor | Drive |
| 3 | VL53L0X breakout | Time-of-flight enemy sensors (left, front, right) |
| 4 | TCRT5000 | Reflective line sensors, one per corner |
| 1 | TSOP38238 | 38 kHz IR receiver for the start / remote command |
| 1 | 18650 Li-ion cell + holder | Power |
| 1 | ST-Link V2 | Flashing and debugging over SWD |
| 1 | USB-UART adapter (3.3 V) | Debug output at 115200 baud |

The robot must fit a 10 × 10 cm footprint and weigh at most 500 g (mini-sumo class).

## Pin map

Source of truth: [`Src/drivers/io.h`](../Src/drivers/io.h).

| Pin | Function | Peripheral | Connected to |
|---|---|---|---|
| PA0 | Line front-left | ADC1_IN0 | TCRT5000 FL |
| PA1 | Line front-right | ADC1_IN1 | TCRT5000 FR |
| PA2 | Line back-left | ADC1_IN2 | TCRT5000 BL |
| PA3 | Line back-right | ADC1_IN3 | TCRT5000 BR |
| PA4 | XSHUT left | GPIO out | VL53L0X left |
| PA5 | XSHUT front | GPIO out | VL53L0X front |
| PA6 | XSHUT right | GPIO out | VL53L0X right |
| PA7 | ToF interrupt (front) | GPIO in | VL53L0X front GPIO1 |
| PA9 | UART TX | USART1_TX | USB-UART RX |
| PA10 | UART RX | USART1_RX | USB-UART TX |
| PB0 | IR receiver | TIM3_CH3 input capture | TSOP38238 OUT |
| PB6 | I²C SCL | I2C1_SCL | all VL53L0X SCL |
| PB7 | I²C SDA | I2C1_SDA | all VL53L0X SDA |
| PB8 | PWM left | TIM4_CH3 | TB6612FNG PWMA |
| PB9 | PWM right | TIM4_CH4 | TB6612FNG PWMB |
| PB12 | Left IN1 | GPIO out | TB6612FNG AIN1 |
| PB13 | Left IN2 | GPIO out | TB6612FNG AIN2 |
| PB14 | Right IN1 | GPIO out | TB6612FNG BIN1 |
| PB15 | Right IN2 | GPIO out | TB6612FNG BIN2 |
| PC13 | Status LED | GPIO out (active low) | on-board LED |

```mermaid
flowchart LR
    BAT[18650 cell] --> TB[TB6612FNG]
    BAT --> REG[3.3 V regulator] --> MCU
    MCU[STM32F401<br>Black Pill]
    MCU -- "PWM PB8/PB9<br>DIR PB12–15" --> TB
    TB --> ML((Left motor))
    TB --> MR((Right motor))
    MCU -- "I²C1 PB6/PB7<br>XSHUT PA4–6" --> TOF[3 × VL53L0X]
    MCU -- "ADC1 PA0–3" --> LINE[4 × TCRT5000]
    IR[TSOP38238] -- "TIM3 capture PB0" --> MCU
    MCU -- "USART1 PA9/PA10" --> PC[PC terminal]
```

## Notes

- **Three VL53L0X on one bus.** They all boot at address `0x29`. The driver holds every sensor in reset with XSHUT, then releases them one at a time and gives each a new address (front `0x30`, left `0x31`, right `0x32`).
- **Line threshold.** A reading below `1200` (12-bit ADC) counts as the white border. See `LINE_WHITE_THRESHOLD` in [`Src/app/line.c`](../Src/app/line.c); recalibrate it on your own dohyo.
- **Enemy ranges.** Anything under 750 mm is treated as on the dohyo; `close` < 200 mm, `mid` < 450 mm ([`Src/app/enemy.c`](../Src/app/enemy.c)).
- **Motor test duty.** `Src/main.c` currently spins both motors at 35 %. Raise `TEST_DUTY` if they only hum.
