# HackCAD — implementation

How the code on `main` realizes the specification: modules, data flow, build and run, configuration,
decisions taken in code and known debt. Pages cite the A- and R- items they realize.

- [Architecture](architecture/index.md)
- [Build and libraries](architecture/build.md)
- [Document store and C interface](architecture/document.md)
- [Project files and recovery](architecture/files.md)
- [Kernel adapter](architecture/kernel.md)
- [Window and projects](architecture/window.md)
- [3D view](architecture/viewport.md)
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
- Followed on a Mac in a fresh build folder with vcpkg's cache: configure, build of 147 steps and all 163 tests passed
  (`build.comment_report` is skipped without Doxygen).
