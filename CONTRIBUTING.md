# Contributing

Issues and pull requests are welcome, whether it's a bug, a better retreat manoeuvre or a port to another board.

1. Fork, then create a branch: `git checkout -b feat/my-change`.
2. Keep `Src/app` free of hardware access; put register code in `Src/drivers` and, if needed, a matching fake in `sim/controller/sim_drivers`.
3. Run `make format && make cppcheck && make tests` (CI runs the same).
4. Try your change in the simulator: `make sim-run`.
5. Use [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `docs:`, `build:` …) and open a PR.
