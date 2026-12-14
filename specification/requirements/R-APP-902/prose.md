**Requirement.** Tests of the core are written with GoogleTest and need neither Qt nor a display. The one test from the project template, which checks that the core's title is "HackCAD", moves from Qt Test to GoogleTest. Tests of the app itself use Qt Test. All of them run with `ctest --test-dir build`, and labels tell them apart: `core` and `shell` here, `build` for checks of the build itself, and later `acceptance` for tutorial steps. Checks done by hand and benchmarks are not part of that command.

**Rationale.** The same core tests must also run on iPadOS and WebAssembly, where Qt is absent (SRC-17#p8). One command for everything is what developers, CI and the issue queue already use.

**Verification.** The tests are listed and run by label, a deliberately wrong expectation makes the command fail, and the core test program starts on a machine without a display.
