# HackCAD — implementation

How the code on `main` realizes the specification: modules, data flow, build and run, configuration,
decisions taken in code and known debt. Pages cite the A- and R- items they realize.

- [Architecture](architecture/index.md)
- [Build and libraries](architecture/build.md)
- [Document store and C interface](architecture/document.md)
- [Project files and recovery](architecture/files.md)
- [Kernel adapter](architecture/kernel.md)
- [Parameters and formulas](architecture/parameters.md)
- [Sketch solver](architecture/sketch-solver.md)
- [Sketches on planes and faces](architecture/sketches.md)
- [Drawing in a sketch](architecture/sketch-drawing.md)
- [Changing a sketch](architecture/sketch-editing.md)
- [Window and projects](architecture/window.md)
- [3D view](architecture/viewport.md)
- [Tester reports](architecture/reports.md)
- [Units and project types](architecture/units-and-types.md)
- [Screens and mockups](architecture/screens.md)
- [Tutorial steps as tests](architecture/acceptance.md)
- [Automatic builds](architecture/ci.md)
- [Smoke builds for iPadOS and WebAssembly](architecture/smoke-builds.md)

## Build and run

- Build: `cmake -S . -B build && cmake --build build`, or `cmake --preset mac-arm64` and
  `cmake --build --preset mac-arm64` ([where the libraries come from](architecture/build.md))
- Test: `ctest --test-dir build`
- Test with a preset: `ctest --preset mac-arm64` (also `linux-x64`, `win-x64`). The presets need Ninja and `VCPKG_ROOT`.
- Qt 6.8 or newer that is installed is used when its folder is in `CMAKE_PREFIX_PATH`; otherwise vcpkg builds Qt too.
- Followed on a Mac on 15 December 2026 in a fresh build folder (`cmake -S . -B build/audit168 -G Ninja`, `VCPKG_ROOT` set, Qt 6.12.1 in
  `CMAKE_PREFIX_PATH`): configure, a build of 333 steps, and `ctest` with 401 tests, of which 398 passed, 2 were skipped and 1 failed. `build.comment_report` is skipped
  without Doxygen and the drag benchmark is skipped in a build without optimisation. The failed one is `screen_clauses`: the design of SCR-PARAM-01,
  SCR-SHELL-06 and SCR-SKETCH-01 changed in the audit of #168, and the copy in `tests/shell/screens/clauses.json` has to be made again with
  `python3 tools/screen_clauses.py` (see [Screens and mockups](architecture/screens.md)).
