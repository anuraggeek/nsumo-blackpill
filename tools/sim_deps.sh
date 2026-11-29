#!/usr/bin/env bash
# Fetch only what the simulator needs: Bots2D and its rendering/physics libraries.
# (A plain `git submodule update --init --recursive` fails, because Bots2D also
#  references Artful Bytes' own robot repos over SSH, which we don't need.)
set -euo pipefail
cd "$(dirname "$0")/.."
git submodule update --init external/bots2d
git -C external/bots2d submodule update --init --depth 1 \
    external/Box2D external/glfw external/glm external/imgui external/stb
echo "Simulator dependencies ready. Next: make sim-run"
