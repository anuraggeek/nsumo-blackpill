# Changelog

All notable changes to this project. Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), versions: [SemVer](https://semver.org/).

## [0.1.0] - 2026-11-29

### Added
- Register-level STM32F401 drivers: GPIO, UART, PWM, ADC, I²C, IR (NEC), TB6612FNG, VL53L0X.
- Application layer: drive, enemy, line, state machine with input history and retreat manoeuvres.
- Hardware bring-up tests (`make TEST=test_xxx`).
- Bots2D desktop simulator running the real `Src/app` code, plus a Windows cross-build.
- Browser simulator published on GitHub Pages.
- CI (format, cppcheck, firmware, tests, simulator), Pages deploy and release workflows.
- Documentation: getting started, hardware, architecture, simulator.
