# HackCAD — implementation

How the code on `main` realizes the specification: modules, data flow, build and run, configuration,
decisions taken in code and known debt. Pages cite the A- and R- items they realize.

- [Architecture](architecture/index.md)
- [Adding a feature: which files each kind of addition touches](architecture/adding-a-feature.md)
- [Build and libraries](architecture/build.md)
- [Document store and C interface](architecture/document.md)
- [Project files and recovery](architecture/files.md)
- [Kernel adapter](architecture/kernel.md)
- [Rebuilding the model](architecture/rebuilding.md)
- [Extrude, Revolve, Sweep and Loft](architecture/model-tools.md)
- [Holes and threads](architecture/holes.md)
- [Fillets and chamfers](architecture/rounds.md)
- [Patterns, mirror and combine](architecture/patterns.md)
- [Shell and draft](architecture/shells.md)
- [Split and two-part enclosure](architecture/splits.md)
- [Fits and sockets](architecture/fits.md)
- [Snap fits, living hinges, springs and diffusers](architecture/print-features.md)
- [Printers and the bed check](architecture/printers.md)
- [Colours and filaments](architecture/print-colours.md)
- [Orient, supports and packing](architecture/print-preparation.md)
- [Library parts and the Library rail](architecture/library.md)
- [Inserting library parts](architecture/inserting-parts.md)
- [The shape of a library part](architecture/part-shapes.md)
- [Lumber and sheet goods](architecture/stock.md)
- [Cutting parts from stock](architecture/stock-cuts.md)
- [Metal stock](architecture/metal-stock.md)
- [Machining jobs](architecture/machining-jobs.md)
- [Jobs that cut both sides](architecture/two-sided-jobs.md)
- [Milling a circuit board](architecture/board-milling.md)
- [Height map for shallow cuts](architecture/height-map.md)
- [Reliefs from pictures and models](architecture/reliefs.md)
- [Tool library and speeds](architecture/tool-library.md)
- [Toolpaths for pockets and contours](architecture/toolpaths.md)
- [Simulation of a job](architecture/toolpath-simulation.md)
- [G-code for the machine](architecture/g-code.md)
- [Setting up a machine](architecture/machine-setup.md)
- [Tolerances and fits](architecture/tolerances.md)
- [Machined faces and geometric tolerances](architecture/machined-faces.md)
- [Assembly](architecture/assembly.md)
- [Joints of the assembly](architecture/assembly-joints.md)
- [Links and motors](architecture/assembly-links.md)
- [Printed gears](architecture/gears.md)
- [Belts and pulleys](architecture/belts.md)
- [Lift mechanisms and their springs](architecture/lift-check.md)
- [Positioning parts](architecture/assembly-positions.md)
- [Explode and interference](architecture/assembly-explode.md)
- [Motion studies](architecture/motion-studies.md)
- [Bill of materials](architecture/bill-of-materials.md)
- [Joinery](architecture/joinery.md)
- [Cabinets, drawers and panels from boards](architecture/cabinets.md)
- [Test fit and build order](architecture/test-fit.md)
- [Turning profile and template](architecture/turning.md)
- [Decoration and inlay](architecture/decoration.md)
- [Cut list, lumber order and sheet layout](architecture/cut-list.md)
- [Printed plans](architecture/plans.md)
- [How each body is made](architecture/processes.md)
- [The space library and approval](architecture/space-library.md)
- [Recent projects, templates and samples](architecture/start-screen.md)
- [Export](architecture/export.md)
- [Import and references](architecture/import.md)
- [Edge profile](architecture/edge-profiles.md)
- [Conditions on features](architecture/conditions.md)
- [Variants and batch export](architecture/variants.md)
- [The history of a part](architecture/history.md)
- [The hint bar and the error coach](architecture/hints-and-coach.md)
- [Built-in tutorials](architecture/tutorials.md)
- [Drawing sheets](architecture/drawings.md)
- [Files for the laser cutter](architecture/cutting.md)
- [The project netlist and the circuit file](architecture/electronics.md)
- [Circuit boards](architecture/circuit-boards.md)
- [Boards linked from KiCad](architecture/kicad-link.md)
- [Promote and jumpers](architecture/promote-and-jumpers.md)
- [Route assist and the ready game controller](architecture/route-assist.md)
- [Breadboards and other proto boards](architecture/proto-boards.md)
- [Show as breadboard](architecture/show-as-breadboard.md)
- [The wiring list and the pin map](architecture/wiring.md)
- [Electronics modules and the mounting plate](architecture/electronics-modules.md)
- [A case around a board](architecture/enclosures.md)
- [Three views of the circuit and the schematic](architecture/circuit-views.md)
- [Names of faces and edges](architecture/naming.md)
- [Sketch solver](architecture/sketch-solver.md)
- [Sketches on planes and faces](architecture/sketches.md)
- [The Sketches panel and copies of a sketch](architecture/sketch-copies.md)
- [Linked and interface sketches](architecture/linked-sketches.md)
- [Another sketch in the open one](architecture/reference-overlays.md)
- [The status block](architecture/status-block.md)
- [The section view](architecture/section-view.md)
- [Drawing in a sketch](architecture/sketch-drawing.md)
- [Changing a sketch](architecture/sketch-editing.md)
- [Patterns in a sketch](architecture/sketch-patterns.md)
- [Rules of a sketch](architecture/sketch-rules.md)
- [Dimensions of a sketch](architecture/dimensions.md)
- [Corners of a shape](architecture/corners.md)
- [A polygon after it is drawn](architecture/polygons.md)
- [Projected edges](architecture/projected-edges.md)
- [Measure](architecture/measure.md)
- [Parameters and formulas](architecture/parameters.md)
- [Window and projects](architecture/window.md)
- [Languages, names and keys](architecture/languages-and-keys.md)
- [3D view](architecture/viewport.md)
- [Speed on the hardware floor](architecture/performance.md)
- [Units and project types](architecture/units-and-types.md)
- [Tester reports](architecture/reports.md)
- [Screens and mockups](architecture/screens.md)
- [Tutorial steps as tests](architecture/acceptance.md)
- [Automatic builds](architecture/ci.md)
- [Release packages](architecture/release.md)
- [Smoke builds for iPadOS and WebAssembly](architecture/smoke-builds.md)
- [Requirements status](requirements-status.md)

## Build and run

- Build: `cmake -S . -B build && cmake --build build`, or `cmake --preset mac-arm64` and
  `cmake --build --preset mac-arm64` ([where the libraries come from](architecture/build.md))
- Test: `ctest --test-dir build`. **The tests need an optimised build.** The plain command sets no build type, so it builds without optimisation, and two speed tests
  (`manyShapesStayQuick` in `viewport_rules_test` and in `viewport_freedom_test`) fail. Add `-DCMAKE_BUILD_TYPE=RelWithDebInfo` to the plain command, or use a preset.
- Faster, on your own computer: `python3 tools/run_tests.py` runs the tests of the preset side by side, on a Mac with 18 processors in about 29 minutes for the 1527 tests of 27 December 2026 (there were 1977 on 30 December)
  ([which tests run alone](architecture/build.md#tests-side-by-side))
- The plain command builds with the libraries that are installed on the computer. On a Mac none are (Homebrew's Open CASCADE is 7.9.3, too old), so it stops
  and names what is missing; the preset needs `VCPKG_ROOT` and Ninja, and without `VCPKG_ROOT` it stops and says so.
- Test with a preset: `ctest --preset mac-arm64` (also `linux-x64`, `win-x64`). The presets need Ninja and `VCPKG_ROOT`.
- Ninja is not part of macOS: install it (`brew install ninja`), or put the one of Qt's installer on the `PATH` (`~/Qt/Tools/Ninja`). Without it
  `cmake --preset mac-arm64` stops with "unable to find a build program corresponding to Ninja".
- Qt 6.8 or newer that is installed is used when its folder is in `CMAKE_PREFIX_PATH`; otherwise vcpkg builds Qt too.
  Building Qt needs a `python3` of 3.10 or newer on the `PATH`: with Apple's `/usr/bin/python3` (3.9) first, vcpkg stops at its tool meson
  (seen on 27 December 2026).
- Tools of the developer, linked into nothing: **clang-tidy** comes with LLVM (Apache 2.0 with LLVM exception). Install it with `brew install llvm`.
  Homebrew keeps LLVM off the PATH so that it does not shadow Apple's tools; add it with
  `echo 'export PATH="$(brew --prefix llvm)/bin:$PATH"' >> ~/.zshrc` and open a new terminal. The build on a Mac keeps Apple's compiler:
  the preset `mac-arm64` names none and CMake finds `/usr/bin/c++`, which LLVM on the PATH does not replace. clang-tidy is for a lint test
  (issue #185: moved-from arguments and missing includes); without it that test is skipped, and the build and the other tests do not need it.
- Make a package to share: `python3 tools/package.py make build/mac-arm64` writes `HackCAD-<version>-macos-arm64.zip` into `build/mac-arm64/package`, and
  `python3 tools/package.py check <that file> --version <version>` unpacks it in a temporary folder and starts it from there. The version is the project's unless
  the build is configured with `-DHACKCAD_VERSION=1.2.3`; `HackCAD --version` prints it. On Linux and Windows the same commands make the `.tar.gz` and the `.zip`
  of that system. A tag `v1.2.3` makes GitHub do this for all three systems and publish a pre-release ([Release packages](architecture/release.md)).
- Progress is followed in the repository's GitHub Discussions, category Status Updates; see [Development process](learn/process.md#following-progress).
- Followed on a Mac on 15 December 2026 (`cmake --preset mac-arm64`, `VCPKG_ROOT` set, Qt 6.12.1 in `CMAKE_PREFIX_PATH`): `ctest` with all tests passed except
  `build.comment_report`, which is skipped without Doxygen. The copy of the design in `tests/shell/screens/clauses.json` was made again with
  `python3 tools/screen_clauses.py` after the audit of #168 (see [Screens and mockups](architecture/screens.md)).
- Followed again on 16 December 2026 in a new clone at `f39a2c8f` (`VCPKG_ROOT` set, Ninja from Qt's tools folder on the PATH, Qt 6.12.1 in `CMAKE_PREFIX_PATH`):
  `cmake --preset mac-arm64` took 8 s with the libraries in vcpkg's cache, the build 523 steps, and `ctest --preset mac-arm64` ran 611 tests in 115 s, all passed;
  `build.comment_report` and `screen_clauses` were skipped (no Doxygen, and no docs worktree beside the clone). The plain `cmake -S . -B build` without
  `VCPKG_ROOT` stopped at once and named the six missing libraries, as the page says it does.
- Followed again on 17 December 2026 in a new clone at `59938856`, under `/tmp` (the scratch folder was removed afterwards), by the steps above, in this order:
  the plain `cmake -S . -B build` stopped at once and named the six missing libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but
  without Ninja on the `PATH` it stopped as the line about Ninja says (the page did not say where to get it; it does now). With `VCPKG_ROOT`, Ninja from Qt's folder and
  Qt 6.12.1 in `CMAKE_PREFIX_PATH`: `cmake --preset mac-arm64` took 7 s, `cmake --build --preset mac-arm64` ran 544 steps in 44 s (the libraries came from vcpkg's cache), and
  `ctest --preset mac-arm64` ran 625 tests in about 6.5 minutes on the first run: 621 passed, `clash_wishes.all_440`, `build.comment_report` and `screen_clauses` were skipped
  (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone), and `lint` ran, since the clang-tidy of Homebrew's LLVM is found without being on the `PATH`.
  **`build.header_self_contained` failed** because the clone was under `/tmp`, which on a Mac is a link to another folder: the test names the headers by their real
  path and the generated checks by the path that CMake was given, so it finds no check for any header. It passed in a clone at a real path (tried at the real path of the scratch folder).
  Fixed in #227: the test compares real paths on both sides, so a clone behind a link passes.
- Followed again on 18 December 2026 in a new clone of `main` (after #38), by the steps above, in this order: the plain `cmake -S . -B build` stopped at once and named the missing
  libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but without Ninja on the `PATH` it stopped as the line about Ninja says. With `VCPKG_ROOT`,
  Ninja from Qt's folder and Qt 6.12.1 in `CMAKE_PREFIX_PATH`: `cmake --preset mac-arm64` took 4 s, `cmake --build --preset mac-arm64` ran 647 steps in 65 s (the libraries came from
  vcpkg's cache), and `ctest --preset mac-arm64` ran 714 tests in 593 s: all passed except `clash_wishes.all_440`, `build.comment_report` and `screen_clauses`, which are
  skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone). Nothing needed correcting.
- Followed again on 19 December 2026 in a new clone at `33d0ba0b`, in a temporary folder (removed afterwards), by the steps above, in this order: the plain `cmake -S . -B build` stopped at once and named
  the missing libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but without Ninja on the `PATH` it stopped as the line about Ninja says. With `VCPKG_ROOT`,
  Ninja from Qt's folder and Qt 6.12.1 in `CMAKE_PREFIX_PATH`: `cmake --preset mac-arm64` took 7 s, `cmake --build --preset mac-arm64` ran 754 steps in 69 s (the libraries came from vcpkg's cache), and
  `ctest --preset mac-arm64` ran 805 tests in 626 s: all passed except `clash_wishes.all_440`, `build.comment_report` and `screen_clauses`, which are skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen,
  and a docs worktree beside the clone). Nothing needed correcting.
- Followed again on 19 December 2026 in a new clone of `main` at `8929c43d`, in a temporary folder (removed afterwards), by the steps above, in this order: the plain `cmake -S . -B build` stopped at once and named the missing libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but without Ninja on the `PATH` it stopped as the line about Ninja says. With `VCPKG_ROOT`, Ninja from Qt's folder and Qt 6.12.1 in `CMAKE_PREFIX_PATH`: `cmake --preset mac-arm64` took 4 s, `cmake --build --preset mac-arm64` ran 779 steps in 76 s (the libraries came from vcpkg's cache), and `ctest --preset mac-arm64` ran 821 tests in 681 s: all passed except `clash_wishes.all_440`, `build.comment_report` and `screen_clauses`, which are skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone). Nothing needed correcting.
- Followed again on 21 December 2026 in a new clone of `main` at `f5501343`, in a temporary folder (removed afterwards), by the steps above, in this order: the plain `cmake -S . -B build` stopped at once and named the missing libraries (that `build` folder has to be deleted before the next try, as the message says; a preset run in it fails with "CMAKE_C_COMPILER not set"); with `VCPKG_ROOT`, Ninja from Qt's folder and Qt 6.12.1 in `CMAKE_PREFIX_PATH`, in a clean folder: `cmake --preset mac-arm64` took 9 s, `cmake --build --preset mac-arm64` ran 938 steps in 99 s, and `python3 tools/run_tests.py --preset mac-arm64` ran 1004 tests: all passed except `clash_wishes.all_440`, `build.comment_report` and `screen_clauses`, which are skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone). The tool chose one job at a time because the computer was busy with other work, so the run took 981 s. Nothing else needed correcting.
- Followed again on 22 December 2026 in a new clone of `main` at `c9261c1b`, in a temporary folder (removed afterwards, with the package), by the steps above, in this order: the plain `cmake -S . -B build` stopped at once and named the missing libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but without Ninja on the `PATH` it stopped as the line about Ninja says (with "CMAKE_C_COMPILER not set" after it, since the clone's `build` folder is then half made; delete it before the next try). With `VCPKG_ROOT`, Ninja from Qt's folder and Qt 6.12.1 in `CMAKE_PREFIX_PATH`, in a clean clone: `cmake --preset mac-arm64` took 10 s, `cmake --build --preset mac-arm64` ran 1041 steps in 2 min 49 s (the libraries came from vcpkg's cache), and `python3 tools/run_tests.py --preset mac-arm64` ran 1106 tests in 22 minutes: all passed except `clash_wishes.all_440`, `build.comment_report` and `screen_clauses`, which are skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone). `python3 tools/package.py make build/mac-arm64` wrote `HackCAD-0.1.0-macos-arm64.zip` (37.1 MB, 108.9 MB unpacked), and `check` on it passed: the app started from the unpacked copy and loaded 626 libraries, none from outside the package and the system. Nothing needed correcting.
- Followed again on 25 December 2026 in a new clone of `main` at `baec786d`, in a temporary folder (removed afterwards), by the steps above, in this order: the plain `cmake -S . -B build` without `VCPKG_ROOT` stopped and named the missing libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but without Ninja on the `PATH` it stopped as the line about Ninja says. With `VCPKG_ROOT`, Ninja from Qt's folder, Qt 6.12.1 in `CMAKE_PREFIX_PATH` and 9 build jobs: `cmake --preset mac-arm64` took 8 s, `cmake --build --preset mac-arm64` ran 1328 steps in 3 min 19 s (the libraries came from vcpkg's cache), and `python3 tools/run_tests.py --preset mac-arm64` ran 1424 tests in 1607 s: 1421 passed, none failed, and `clash_wishes.all_440`, `build.comment_report` and `screen_clauses` were skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone). `tools/package.py make` and `check` passed: a 38.7 MB zip, 113.6 MB unpacked, which started and loaded 628 libraries. The plain command with `VCPKG_ROOT` set, which builds without optimisation, built the two speed tests, and both failed as the line about the build type now says (a change took 25 s where 2 s is the limit; the other test ran into Qt's limit of five minutes).
- Followed again on 27 December 2026 in a new clone of `main` at `546eac00`, in a temporary folder (removed afterwards), by the steps above, in this order: the plain `cmake -S . -B build` without `VCPKG_ROOT` stopped and named the missing libraries; the preset without `VCPKG_ROOT` stopped and said so; with `VCPKG_ROOT` but without Ninja on the `PATH` and without `CMAKE_PREFIX_PATH` it stopped after vcpkg failed to build meson with Apple's Python 3.9 (now said above), and then gave the message about Ninja. With `VCPKG_ROOT`, Ninja from Qt's folder, Qt 6.12.1 in `CMAKE_PREFIX_PATH` and 9 build jobs: `cmake --preset mac-arm64` took 8 s, `cmake --build --preset mac-arm64` ran 1435 steps in 3 min 35 s without a warning (the libraries came from vcpkg's cache), and `python3 tools/run_tests.py --preset mac-arm64 --jobs 9` ran 1527 tests in 1745 s: 1524 passed, none failed, and `clash_wishes.all_440`, `build.comment_report` and `screen_clauses` were skipped (they need `HACKCAD_LONG_TESTS=1`, Doxygen, and a docs worktree beside the clone). `tools/package.py make` and `check` passed: a 39.4 MB zip, 115.7 MB unpacked, which started and loaded 628 libraries. The plain command with `VCPKG_ROOT` set, which builds without optimisation, was not tried this time.
- Checked on 30 December 2026 at `46d20036`, in part only, on a computer that was fully loaded. Tried in a new clone: the plain `cmake -S . -B build` without
  `VCPKG_ROOT` stopped and named the six missing libraries, and `cmake --preset mac-arm64` without `VCPKG_ROOT` stopped and said so. Only read against
  `CMakeLists.txt`, `cmake/`, `CMakePresets.json`, `vcpkg.json` and `tools/`: every other step, from the build with `VCPKG_ROOT` to the tests and the package.
