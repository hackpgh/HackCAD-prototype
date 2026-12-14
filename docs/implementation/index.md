# HackCAD — implementation

How the code on `main` realizes the specification: modules, data flow, build and run, configuration,
decisions taken in code and known debt. Pages cite the A- and R- items they realize.

- [Architecture](architecture/index.md)
- [Build and libraries](architecture/build.md)
- [Document store and C interface](architecture/document.md)
- [Kernel adapter](architecture/kernel.md)
- [Screens and mockups](architecture/screens.md)

## Build and run

- Build: `cmake -S . -B build && cmake --build build`, or `cmake --preset mac-arm64` and
  `cmake --build --preset mac-arm64` ([where the libraries come from](architecture/build.md))
- Test: `ctest --test-dir build`
