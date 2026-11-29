<div align="center">

# 🤖 Nsumo · Black Pill

**A 10 × 10 cm autonomous mini-sumo robot in bare-metal C on the STM32F401 "Black Pill",<br>with a desktop physics simulator and a playable in-browser twin.**

[![CI](https://github.com/anuraggeek/nsumo-blackpill/actions/workflows/ci.yml/badge.svg)](https://github.com/anuraggeek/nsumo-blackpill/actions/workflows/ci.yml)
[![Live demo](https://img.shields.io/badge/▶_play-browser_simulator-f97316)](https://anuraggeek.github.io/nsumo-blackpill/)
[![Release](https://img.shields.io/github/v/release/anuraggeek/nsumo-blackpill?include_prereleases&label=release&color=22c55e)](https://github.com/anuraggeek/nsumo-blackpill/releases)
![MCU](https://img.shields.io/badge/MCU-STM32F401CCU6-03234B?logo=stmicroelectronics&logoColor=white)
![Language](https://img.shields.io/badge/C11-bare--metal-A8B9CC?logo=c&logoColor=white)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

<img src="docs/assets/sim-match.gif" width="420" alt="Nsumo finding and pushing the opponent out of the dohyo in the Bots2D simulator">

<sub>The real <code>Src/app</code> state machine, compiled for the PC and running in the Bots2D physics simulator.</sub>

[**▶ Play in your browser**](https://anuraggeek.github.io/nsumo-blackpill/) · [Getting started](docs/getting-started.md) · [Hardware](docs/hardware.md) · [Architecture](docs/architecture.md) · [Simulator](docs/simulator.md)

</div>

---

## ✨ Highlights

- **No HAL, no CubeMX code.** Register-level drivers for GPIO, UART, PWM (TIM4), ADC, I²C, IR capture (TIM3), the TB6612FNG motor driver and a full VL53L0X time-of-flight driver.
- **One brain, three bodies.** The same `Src/app` C code runs on the robot, in a native desktop simulator ([Bots2D](https://github.com/artfulbytes/bots2d) + Box2D physics) and in a JavaScript port you can play in the browser.
- **Table-driven state machine.** `WAIT → SEARCH → ATTACK → RETREAT`, plus a `MANUAL` mode driven by an IR remote, with an input-history buffer that remembers where the enemy was last seen.
- **Terminal-first workflow.** `make`, `make flash`, `make tests`, `make cppcheck`, `make format`. STM32CubeIDE still works if you prefer it.
- **CI on every push.** Format check, static analysis, firmware and test builds, and a simulator build. Tagged releases ship `.bin` files and a ready-to-run Windows simulator.

## 🚀 Quick start

```bash
git clone https://github.com/anuraggeek/nsumo-blackpill.git
cd nsumo-blackpill

make                        # build firmware   → build/nsumo/nsumo.bin
make flash                  # flash over ST-Link
make TEST=test_vl53l0x flash  # flash one hardware bring-up test

make sim-deps && make sim-run # desktop simulator (Linux / WSL)
```

**On Windows, no toolchain needed:** download `nsumo-sim-windows-x64.zip` from [Releases](https://github.com/anuraggeek/nsumo-blackpill/releases), unzip it and double-click `run_sim.bat`.

**Controls:** <kbd>Space</kbd> = IR remote OK (start / stop) · <kbd>↑</kbd><kbd>↓</kbd><kbd>←</kbd><kbd>→</kbd> drive the opponent · <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> + scroll move the camera.

Full setup, including toolchain installation on Windows, is in [docs/getting-started.md](docs/getting-started.md).

## 🧠 How it thinks

```mermaid
stateDiagram-v2
    direction LR
    [*] --> WAIT
    WAIT --> SEARCH: IR command
    SEARCH --> SEARCH: timeout (rotate ⇄ forward)
    SEARCH --> ATTACK: enemy seen
    SEARCH --> RETREAT: line detected
    ATTACK --> ATTACK: enemy still seen
    ATTACK --> SEARCH: enemy lost / timeout
    ATTACK --> RETREAT: line detected
    RETREAT --> SEARCH: manoeuvre finished
    SEARCH --> MANUAL: IR command
    ATTACK --> MANUAL: IR command
    RETREAT --> MANUAL: IR command
```

Each loop reads the three range sensors and four line sensors, turns them into a single event (command > internal > timeout > line > enemy) and looks up the next state in a transition table. Details in [docs/architecture.md](docs/architecture.md).

## 🔩 Hardware

| Part | Choice |
|---|---|
| MCU | STM32F401CCU6 Black Pill (Cortex-M4F, 84 MHz, 256 KB flash) |
| Drive | 2 × N20 6 V 400 RPM gear motors · TB6612FNG dual H-bridge |
| Enemy sensors | 3 × VL53L0X time-of-flight (left, front, right) on I²C1 |
| Line sensors | 4 × TCRT5000 reflective sensors, one per corner, on ADC1 |
| Start module | TSOP38238 IR receiver, NEC protocol |
| Power | 1 × 18650 Li-ion cell |

Pin map and wiring notes: [docs/hardware.md](docs/hardware.md).

## 🖥️ Two simulators

| | Desktop (Bots2D) | Browser |
|---|---|---|
| Runs | the **real C code** from `Src/app`, unchanged | a JavaScript port of the same state machine |
| Physics | Box2D | simple 2D kinematics |
| Get it | `make sim-run` or the Windows zip | [**open the link**](https://anuraggeek.github.io/nsumo-blackpill/) |

<p align="center"><img src="docs/assets/sim-browser.png" width="720" alt="Browser simulator showing live state, sensor readings and motor duty"></p>

## 📁 Repository layout

```
Src/
├── app/        state machine, drive, enemy & line logic   ← shared by robot + simulators
├── common/     ring buffer, assert handler, helpers
├── drivers/    STM32F401 register-level drivers
├── test/       hardware bring-up tests (make TEST=test_xxx)
└── main.c
sim/            Bots2D desktop simulator (C++) + simulated drivers
docs/           browser simulator (GitHub Pages) and documentation
tools/          test runner, simulator deps, Dockerfile
external/       bots2d (git submodule)
Startup/  STM32F401CCUX_FLASH.ld   startup code and linker script
```

## 🗺️ Roadmap

- [x] Register-level drivers: GPIO, UART, PWM, ADC, I²C, IR (NEC)
- [x] TB6612FNG motor driver and VL53L0X range driver
- [x] State machine with input history and retreat manoeuvres
- [x] Desktop simulator running the real application code
- [x] Browser simulator, CI and release pipeline
- [ ] Bring-up of all sensors on the assembled robot (`Src/main.c` is currently the motor test)
- [ ] Switch `main.c` to `state_machine_run()` and tune speeds/timeouts on a real dohyo
- [ ] Custom PCB to replace the hand-wired prototype

## 🙏 Credits

This project follows the excellent **[Embedded System Project Series](https://www.youtube.com/@artfulbytes)** by **Artful Bytes**, who designed the original Nsumo robot on an MSP430. The state machine, input history and retreat logic are adapted from [artfulbytes/nsumo_video](https://github.com/artfulbytes/nsumo_video), and the desktop simulator is built on [artfulbytes/bots2d](https://github.com/artfulbytes/bots2d), both MIT-licensed.

What's new here: a port to the STM32F401 Black Pill with its own register-level drivers, a terminal build for Windows and Linux, the browser simulator, and the CI/release pipeline.

## 📄 License

[MIT](LICENSE). Portions © Artful Bytes, used under the MIT licence.
