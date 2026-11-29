# Architecture

## Layers

```mermaid
flowchart TB
    subgraph APP["Src/app — portable C, no hardware access"]
        SM[state_machine.c] --> RET[state_retreat.c]
        SM --> HIST[input_history.c]
        SM --> DRV[drive.c]
        SM --> EN[enemy.c]
        SM --> LN[line.c]
    end
    subgraph HW["Src/drivers — STM32F401 registers"]
        TB[tb6612fng] --> PWM[pwm / TIM4]
        VL[vl53l0x] --> I2C[i2c]
        ADC[adc]
        IR[ir_remote / TIM3]
        IO[io]
        UART[uart]
        MCU[mcu_init]
    end
    subgraph SIM["sim/controller/sim_drivers — Bots2D"]
        STB[tb6612fng.c]
        SVL[vl53l0x.c]
        SADC[adc.c]
        SIR[ir_remote.c]
    end
    DRV --> TB
    DRV -.simulator build.-> STB
    EN --> VL
    EN -.-> SVL
    LN --> ADC
    LN -.-> SADC
    SM --> IR
    SM -.-> SIR
```

`Src/app` only talks to driver *headers*. The firmware links the real drivers; the simulator links `sim/controller/sim_drivers/*` with the same function signatures, so the application layer compiles unchanged for both.

## Main loop

Every iteration of `state_machine_run()`:

1. **Read inputs** — `enemy_get()` (3 × VL53L0X), `line_get()` (4 × ADC), `ir_remote_get_cmd()`.
2. **Save history** — the reading goes into a small ring buffer (`input_history`), so SEARCH can turn towards the side the enemy was *last* seen.
3. **Pick one event**, in priority order:
   `COMMAND` (IR) › internal event (e.g. retreat `FINISHED`) › `TIMEOUT` › `LINE` › `ENEMY` › `NONE`.
4. **Look up** `(current state, event)` in the `state_transitions[]` table and call the next state's `enter` function.

## States

| State | What it does | Leaves when |
|---|---|---|
| `WAIT` | Motors off | any IR command → `SEARCH` |
| `SEARCH` | Alternates *rotate* (400 ms, towards last-seen side) and *forward* (3 s) | enemy → `ATTACK`, line → `RETREAT` |
| `ATTACK` | Front: full speed ahead. Left/right: fast arc turn towards it | enemy lost / 5 s timeout → `SEARCH`, line → `RETREAT` |
| `RETREAT` | Runs a short sequence of moves chosen from which line sensors fired and where the enemy is | sequence done → `SEARCH` |
| `MANUAL` | Arrow keys on the IR remote drive the robot; anything else stops | — |

### Retreat manoeuvres

`state_retreat.c` holds a table of up to three timed moves per manoeuvre:
`REVERSE`, `FORWARD`, `ROTATE_LEFT/RIGHT`, `ARCTURN_LEFT/RIGHT`, `ALIGN_LEFT/RIGHT`.
Which one runs depends on the line position (front/back/left/right/diagonal) and whether the enemy is in front — e.g. if the front line fires *while* the enemy is ahead, the robot aligns instead of backing off, so it doesn't give up a push at the edge.

## Drivers

| Driver | Peripheral | Notes |
|---|---|---|
| `mcu_init` | RCC, SysTick | clocks, `busy_wait_ms()` |
| `io` | GPIO | one enum entry per pin, see [hardware.md](hardware.md) |
| `uart` | USART1 | 115200 8N1, ring-buffered TX for `printf`-style tracing |
| `pwm` | TIM4 CH3/CH4 | motor speed |
| `tb6612fng` | GPIO + `pwm` | direction + duty per side |
| `adc` | ADC1 IN0–3 | line sensors |
| `i2c` | I2C1 | blocking reads/writes used by the ToF driver |
| `vl53l0x` | `i2c` + XSHUT | full init (SPAD setup, reference calibration); sensors re-addressed to 0x30/0x31/0x32 |
| `ir_remote` | TIM3 CH3 capture | NEC decoding |

## Tests

`Src/test/test.c` holds one bring-up function per peripheral. Build and flash any of them on its own:

```bash
make TEST=test_led flash
make TEST=test_uart flash
make TEST=test_ir_remote flash
make TEST=test_tb6612fng flash
make TEST=test_adc_line flash
make TEST=test_vl53l0x flash
make tests                    # build them all (CI does this)
```
