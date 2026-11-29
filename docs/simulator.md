# Simulators

<p align="center"><img src="assets/sim-match.gif" width="420" alt="Desktop simulator match"></p>

## 1. Browser simulator (zero install)

**▶ <https://anuraggeek.github.io/nsumo-blackpill/>**

A single HTML file ([`docs/index.html`](index.html)) with a JavaScript port of the state machine in `Src/app`. It shows the current state and substate, the timer, all three range readings, the four line-sensor values and the motor duty in real time.

- Press **START / STOP** (or <kbd>Space</kbd>) to start a match.
- Drive the green opponent with <kbd>W</kbd><kbd>A</kbd><kbd>S</kbd><kbd>D</kbd> or the arrow keys.
- After the first command, the remote arrows switch the robot into `MANUAL`.

It is published automatically by [`.github/workflows/pages.yml`](../.github/workflows/pages.yml) whenever `docs/` changes on `main`. You can also just open the file locally.

## 2. Desktop simulator (real firmware code)

`sim/` compiles the **unchanged** C files from `Src/app` together with simulated drivers in `sim/controller/sim_drivers/` and the [Bots2D](https://github.com/artfulbytes/bots2d) engine (Box2D physics, GLFW + OpenGL rendering, Dear ImGui).

```
Src/app/*.c  ──►  drive_set(), enemy_get(), line_get(), ir_remote_get_cmd()
                         │
         firmware build  │  simulator build
                         ▼
 Src/drivers/*.c (registers)     sim/controller/sim_drivers/*.c (Bots2D objects)
```

### Windows: download and run

1. Grab `nsumo-sim-windows-x64.zip` from the [latest release](https://github.com/anuraggeek/nsumo-blackpill/releases).
2. Unzip, double-click `run_sim.bat`.

### Linux / WSL: build from source

```bash
sudo apt install cmake g++ xorg-dev libgl1-mesa-dev
make sim-deps      # fetches Bots2D + Box2D, GLFW, GLM, ImGui, stb
make sim-run
```

> Use `make sim-deps` instead of `git submodule update --init --recursive`: Bots2D also links Artful Bytes' own robot repos over SSH, which aren't needed and fail to clone without an SSH key.

### Cross-compile the Windows `.exe` (from Linux / WSL)

```bash
sudo apt install g++-mingw-w64-x86-64-posix
make sim-windows   # → sim/windows/bin/nsumo_sim.exe (static, no DLLs)
```

Then `run_sim.bat` in the repo root starts it.

### Controls

| Key | Action |
|---|---|
| <kbd>Space</kbd> | IR remote OK: start the match, press again to stop |
| <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> | Drive the opponent |
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd>, scroll | Move / zoom the camera, <kbd>R</kbd> resets it |
| <kbd>Esc</kbd> | Quit |

<p align="center"><img src="assets/sim-desktop.png" width="640" alt="Desktop simulator start screen"></p>
