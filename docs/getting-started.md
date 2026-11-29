# Getting started

## 1. Tools

| Tool | Why | Windows | Linux |
|---|---|---|---|
| Arm GNU Toolchain | compile for Cortex-M4 | [Arm GNU Toolchain installer](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) (tick *Add to PATH*) | `sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi` |
| make | build | Git Bash + `winget install ezwinports.make` | preinstalled |
| Flasher | write the `.bin` | [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) (`STM32_Programmer_CLI.exe` on PATH) | `sudo apt install stlink-tools` |
| Serial terminal | read UART output | PuTTY's `plink` | `picocom` |
| Optional | static analysis / formatting | `cppcheck`, `clang-format` | `sudo apt install cppcheck clang-format` |

Prefer containers? `docker build -t nsumo -f tools/dockerfile .` then `docker run --rm -v "$PWD":/work -w /work nsumo make`.

## 2. Build

Run from the repo root (on Windows, from **Git Bash**):

```bash
make                 # firmware → build/nsumo/nsumo.{elf,bin,map}
make size            # flash / RAM usage
make symbols         # biggest symbols last
```

## 3. Flash

Wire the ST-Link to the Black Pill's SWD header (SWDIO, SWCLK, GND, 3V3), then:

```bash
make flash
```

## 4. Bring up the hardware one piece at a time

```bash
make TEST=test_led flash        # blink PC13
make TEST=test_uart flash       # then: make terminal PORT=COM5   (or /dev/ttyUSB0)
make TEST=test_tb6612fng flash  # motors forward / reverse
make TEST=test_adc_line flash   # print the four line-sensor values
make TEST=test_vl53l0x flash    # print the three ranges
make TEST=test_ir_remote flash  # print decoded NEC commands
```

## 5. Before you push

```bash
make format     # clang-format, same rules as CI
make cppcheck   # static analysis, same flags as CI
make tests      # every test still builds
```

## STM32CubeIDE

The `.project` / `.cproject` files are kept, so *File → Open Projects from File System…* on the repo folder still works for debugging with breakpoints.

## Making a release

```bash
git tag v0.2.0 && git push origin v0.2.0
```

[`release.yml`](../.github/workflows/release.yml) builds the firmware, every test image and the Windows simulator, and attaches them to a GitHub Release.
