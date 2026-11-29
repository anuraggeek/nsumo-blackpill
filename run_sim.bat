@echo off
rem Starts the Nsumo 2D simulator (your Src\app code running against Bots2D).
rem SPACE = IR remote OK (start, press again to stop). Arrow keys drive the opponent.
rem W A S D and the scroll wheel move the camera, Esc quits.
cd /d "%~dp0sim\windows\bin"
if not exist nsumo_sim.exe (
    echo sim\windows\bin\nsumo_sim.exe is missing. Build it with: make sim-windows
    pause
    exit /b 1
)
start "" nsumo_sim.exe
