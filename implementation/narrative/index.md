# HackCAD — implementation

How the code on `main` realizes the specification: modules, data flow, build and run, configuration,
decisions taken in code and known debt. Pages cite the A- and R- items they realize.

- [Architecture](architecture/index.md)

## Build and run

- Build: `cmake -S . -B build && cmake --build build`
- Test: `ctest --test-dir build`
