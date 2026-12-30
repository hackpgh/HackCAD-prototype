---
title: Build and libraries
---

# Build and libraries

How HackCAD is built, where its libraries come from and how its tests are registered. It realizes A-BLD-1 and
part of A-TEST-1, and implements R-APP-901, R-APP-902 and R-APP-903.

## From a command to a build

```mermaid
flowchart TD
  start["cmake -S . -B build<br/>or cmake --preset name"] --> root{"VCPKG_ROOT set?"}
  root -->|yes| qt{"Qt 6 in CMAKE_PREFIX_PATH?"}
  root -->|"no, plain command"| machine["Installed libraries"]
  root -->|"no, preset"| stop1["Stops: set VCPKG_ROOT"]
  qt -->|yes| own["vcpkg builds everything but Qt"]
  qt -->|no| all["vcpkg builds everything"]
  machine --> check{"All found and new enough?"}
  own --> check
  all --> check
  check -->|no| stop2["Stops: names each missing library<br/>and the preset to use"]
  check -->|yes| build["hackcad_core, then the app and the tests"]
```

| File | What it does |
|---|---|
| `vcpkg.json` | The libraries and the one vcpkg commit (`builtin-baseline`) that fixes their versions. `ports/` holds overlay ports for libraries vcpkg does not have: PlaneGCS. The feature `shell` holds Qt, `renderer` holds Dawn, `tests` holds GoogleTest. |
| `CMakePresets.json` | `mac-arm64`, `linux-x64` and `win-x64`: Ninja, shared libraries, build folder `build/<preset>`. `linux-x64` and `win-x64` choose Clang, for C++ and for the one C file, a test. Each shows only on its own system. `ios-arm64` and `wasm` build the core and its tests for the [smoke builds](smoke-builds.md). |
| `cmake/HackCADLibrarySource.cmake` | Runs before `project()`. Picks vcpkg or the installed libraries, the triplet, and where Qt comes from. |
| `cmake/HackCADLibraries.cmake` | Finds the libraries and reports all missing ones in one message. |
| `cmake/HackCADWarnings.cmake` | Warnings for our own code, as errors. Outside Windows it also includes `cmake/portability_prelude.h` before each C++ file, and with libc++ (the Mac) it defines `_LIBCPP_REMOVE_TRANSITIVE_INCLUDES` and `_LIBCPP_ABI_USE_WRAP_ITER_IN_STD_ARRAY` (#179). |
| `cmake/portability_prelude.h` | Makes the Mac refuse what only Linux and Windows refused before: it includes the POSIX headers that Linux's library brings in by itself (`unistd.h`, `fcntl.h`, `string.h`, `strings.h`, `sys/stat.h`), so a helper named `write` or `open` clashes here too, and it defines `near`, `far`, `small` and `interface` as the headers of Windows do, so a name like these stops the build. Not used on Windows, where the real headers do it. |
| `cmake/HackCADHeaders.cmake` | `hackcad_check_headers()` compiles each header of `include/` and `src/` alone, twice in one file, with the include paths of the library that owns it; target `headers_self_contained`, not part of the normal build. |
| `cmake/HackCADChecks.cmake` | Memory checks and coverage; see [Automatic builds](ci.md). Also finds clang-tidy for the test `lint`: first the one of the compiler's version, then any, on the PATH first and then in Homebrew's `llvm`, which is not on the PATH (#185). |
| `.clang-tidy` | The two checks of the test `lint`, and why the others are off |
| `cmake/HackCADData.cmake` | Builds `hc_schema.json` and the files in `data/` into the core; see [Document store](document.md) and [Units and project types](units-and-types.md). |
| `cmake/HackCADLibraryList.cmake` | Writes the list of static libraries the core is made of, for the pack of the iPad ([Smoke builds](smoke-builds.md)). |
| `cmake/HackCADSmoke.cmake`, `cmake/triplets/`, `cmake/ports-wasm/` | What only the builds for iPadOS and WebAssembly need ([Smoke builds](smoke-builds.md)). |
| `cmake/HackCADTests.cmake` | The functions that register tests with their label, and the big ones in parts. |
| `cmake/HackCADAlone.cmake`, `cmake/IsolateCoreTests.cmake.in` | Which tests run alone, read from their sources ([Tests side by side](#tests-side-by-side)). |

## Options

| Option | Default | Meaning |
|---|---|---|
| `HACKCAD_BUILD_SHELL` | `ON` | `OFF` builds the core and its tests without looking for Qt or Dawn. |
| `HACKCAD_LIBRARIES` | `auto` | `vcpkg` or `system` to decide regardless of `VCPKG_ROOT`. The presets set `vcpkg`. |
| `HACKCAD_QT` | `auto` | With vcpkg: `installed` uses the Qt on the computer, `vcpkg` builds the pinned one. |
| `HACKCAD_WARNINGS_AS_ERRORS` | `ON` | `OFF` lets a compiler with new warnings finish. |
| `HACKCAD_SANITIZE` | `OFF` | `ON` stops a program at memory errors and undefined behaviour. Clang on macOS or Linux only. |
| `HACKCAD_COVERAGE` | `OFF` | `ON` records which lines run. Clang on macOS or Linux only. |
| `BUILD_TESTING` | `ON` | `OFF` leaves out the tests and GoogleTest. |

The source of the libraries and of Qt is chosen once per build folder. To change it, delete the folder or add
`--fresh`.

## Versions

| Library | Pinned | Oldest accepted when installed |
|---|---|---|
| Open CASCADE | 8.0.1 | 8.0 |
| Eigen | 5.0.1 | 5.0 |
| PlaneGCS | FreeCAD 26.3, commit `bdfd04f`, from the overlay port `ports/planegcs` | 26.3 |
| Qt | 6.12.1 | 6.8 |
| Dawn | 20261203.214319 | Any; it reports no version |
| GoogleTest | 1.18.0 | 1.15 |

An installed Qt is not pinned: its version is whatever the computer has. On 14 December 2026 Homebrew's Open CASCADE
was 7.9.3, too old, so on a Mac the plain commands need `VCPKG_ROOT`.
No system offered Dawn as a package. Building it takes about 25 minutes of processor time, once; then it comes from vcpkg's cache.

## What keeps the core and the app apart

`hackcad_core` is a static library that publishes only the folder `include/`. Open CASCADE is linked `PRIVATE` to the
object library `hackcad_kernel`, whose objects become part of the core, so its headers reach neither the app nor the rest
of the core ([Kernel adapter](kernel.md)). Eigen and PlaneGCS are `PRIVATE` to the core, and only `src/core/sketch/solver.cpp` includes PlaneGCS ([Sketch solver](sketch-solver.md)). `hackcad_kernel` is built with `VISIBILITY_INLINES_HIDDEN`: on Linux an executable exports an inline function of Open CASCADE that a shared library also has, and the library then calls the executable's copy; under the sanitizers that was `NCollection_TListNode<int>::delNode` from `loft.cpp`, which freed memory of another allocator and failed seven core tests (#30). Open CASCADE and PlaneGCS stay shared libraries, as their LGPL asks. `hackcad_shell`
publishes `src/shell/`, not `src/`, for the same reason: with `src/` on the include path, `core/title.h` would
compile in shell code.

`hackcad_renderer` links Dawn `PRIVATE`, so only `src/render/renderer.cpp`, `renderer_pen.cpp` and `renderer_inside.h` see it; see [3D view](viewport.md).

## Tests

`ctest --test-dir build` runs everything; `-L <label>` picks a group. One test runs after another.

**The tests need an optimised build**, which the presets make (`RelWithDebInfo`). The plain `cmake -S . -B build` sets no build type, so it builds without optimisation and two speed tests, `manyShapesStayQuick` of `viewport_freedom_test` and of `viewport_rules_test`, fail. Add `-DCMAKE_BUILD_TYPE=RelWithDebInfo` to the plain command, or use a preset.
`python3 tools/run_tests.py` runs the same tests side by side ([below](#tests-side-by-side)).

| Label | Tests | Registered with |
|---|---|---|
| `core` | One per GoogleTest case in `tests/core/`, for example `title.names_the_app`, and in `tests/render/` | `hackcad_add_core_tests(<program>)` |
| `shell` | One per Qt Test program in `tests/shell/`, run without a display; `viewport_window_test` needs one | `hackcad_add_shell_test(<program>)` |
| `build` | Python checks of the build itself, and `dependency_record` | `hackcad_add_build_test(<name> <script>)` |

| Build check | What would make it fail |
|---|---|
| `build.manifest` | A library the build looks for that is not in `vcpkg.json`; a second baseline; a preset with the wrong triplet |
| `build.configure` | The wrong source or triplet; a missing library that is not named. Uses a stand-in for vcpkg, so it downloads nothing |
| `build.no_qt_in_core` | A Qt symbol in the core, or Qt loaded by its test program. It also checks that it does find Qt in the shell |
| `build.shell_isolation` | Shell code that can include `core/title.h` or `TopoDS_Shape.hxx` |
| `build.kernel_boundary` | Core code outside the kernel adapter that can include `TopoDS_Shape.hxx`; a viewer module of Open CASCADE that is loaded |
| `build.labels` | A test without exactly one label |
| `build.failing_test_fails` | A failing GoogleTest case that does not fail the `ctest` command |
| `build.warnings` | A warning in our code that does not stop the build, or one in a library header that does. Since #179 also each of these, compiled on purpose, that does not stop it: a designated initializer that leaves out a field (fails, never skips, where the compiler lacks the warning); a helper named like a POSIX function called as `::write(a, b)`; a name the headers of Windows define (`near`); `std::sort` with only `<vector>` included (libc++ only); a `std::array` iterator taken as a pointer (libc++ or Windows) |
| `build.header_self_contained` | A header under `include/` or `src/` that no check compiles alone (headers and checks are compared by their real paths, so a clone behind a link such as `/tmp` on a Mac passes, #227), or one that does not compile alone, for example one using `QElapsedTimer` or `std::string` without its include. About 8 s on a Mac; runs serially |
| `build.portable_names` | A function defined outside a named namespace with the name of a POSIX or Windows function (`write`, `read`, `open`, `close`, `link`, `index`, `time`, `signal`, `min`, `max`), a name the headers of Windows define (`near`, `far`, `small`, `interface`, `ERROR`) anywhere, or a call with a leading `::` that is not on its list with a reason (#185) |
| `build.shadowed_members` | A parameter or variable in `src/` (not `src/render`, whose lambdas MSVC passes) that hides a member of its class: MSVC stops on it as C4458 under `/W4 /WX`, clang says it under `-Wshadow`. Two probes (`shadowed_member.cpp`, `unshadowed_member.cpp`) show that the old line is found and the repaired one is not; only on clang, and it uses all processors (#308) |
| `lint` | clang-tidy on every file of `src/` in the compile database: a variable read after it was moved, also in one call such as `keep(rule.count(), std::move(rule))`, whose order differs between compilers (`bugprone-use-after-move`); a name of the standard library without the include of its header (`misc-include-cleaner`, for names of the standard library only). Each has a probe in `tests/buildsystem/probes` that must fail. Skipped without clang-tidy 18 or later, except where `HACKCAD_REQUIRE_LINT=1`. About 12 s with 18 processors on a Mac; runs serially (#185) |
| `build.isolation` | A test program that measures or waits for time, or that uses the settings folder of Qt's test mode, and may run beside others; one that draws with the graphics card and does not hold the lock `graphics` or run alone. It reads the sources and what they include, and compares them with what `ctest --show-only=json-v1` says (#311) |
| `build.shards` | A row of `screens_test`, `appearance_test` or `idle_test` that no part looks at, or that two parts look at. It asks the programs themselves for their rows, so a new screen needs no entry anywhere (#311) |
| `build.run_tests` | `tools/run_tests.py` starting more tests than the computer has room for, or hiding a failure (#311) |
| `build.sanitizers` | A read past an array or a signed overflow that `HACKCAD_SANITIZE` lets pass |
| `build.coverage_report` | Untested code missing from the report, or a low percentage that fails it |
| `build.comment_report` | An uncommented class or function missing from the report. Skipped without Doxygen |
| `build.screen_clauses`, `screen_clauses` | A fault in the copy of the design that the mockup check reads; a copy that differs from the design. The second is skipped without the docs worktree; see [Screens and mockups](screens.md) |
| `build.workflow` | A missing preset, trigger, cache key part or download in the workflow, or more than read access |
| `build.benchmarks` | `tools/benchmarks.py` letting a case over its budget or more than 10% slower than the version before pass, failing on a slowdown seen in one run only, or failing without naming the case; see [Automatic builds](ci.md#the-comparison-of-times) |
| `build.dependency_check`, `dependency_record` | A library or GitHub action without a complete entry in `docs/dependencies.md`, a licence that is not allowed, a static LGPL library, an action not named by a commit hash |

### Tests side by side

`python3 tools/run_tests.py [--preset <preset>] [--jobs <n>] [arguments for ctest]` runs `ctest --preset … --parallel <n>`. Without
`--jobs` it takes half of the processors, or fewer when the computer is busy already: never more than the processors that are free when it
starts. It is for the developer's computer. Plain `ctest`, and so GitHub's machines and the build with sanitizers, still runs one test
after another: their time limits were set under that load, and side by side has not been tried there.

On a Mac with 18 processors, with another build running beside it, all 1001 tests took 755 to 811 s side by side and 956 s one after
another (#311). Most of the time is still in tests that run alone or hold the lock `graphics` (about 800 s of the 811), so more
processors do not help much: without the lock it would be about 520 s.

What a test may run beside is not on a list. `cmake/HackCADAlone.cmake` reads each program's sources, with the headers of `tests/` they
include, when CMake runs:

| The sources | The test |
|---|---|
| Read a clock or wait (`steady_clock`, `QElapsedTimer`, `sleep_for`) | Runs alone (`RUN_SERIAL`). For the core, whose cases are found after the build, `cmake/IsolateCoreTests.cmake.in` does this when `ctest` starts |
| Draw with the graphics card (`missingGraphics()`) | Runs alone; it is skipped where there is no graphics device |
| Use the settings folder of Qt's test mode (`setTestModeEnabled`) | Runs alone, as that folder is one for all programs |

`screens_test`, `appearance_test` (also with wider letters) and `idle_test` were half of the time of all tests. `hackcad_add_sharded_test`
registers each of them in parts:

| Part | Looks at | Beside others |
|---|---|---|
| `<test>.graphics_1_of_4` … `4_of_4` | A quarter each of the rows whose screen shows the model | Yes, but one at a time among all that hold the lock `graphics` |
| `<test>.plain_1_of_2`, `2_of_2` | Half each of the other rows | Yes |
| `<test>.others` | The test functions that are not one row per screen | Alone |

`tests/shell/shard.h` deals the rows out in turn, by `HACKCAD_TEST_SHARD` in the environment (`graphics 2/4`, `plain 1/2`, `others`). A
program started without it looks at everything. A part prints one skipped row, "looked at by other runs", where a function has none for it.

## Tests on a busy computer

Several builds and test runs may share one computer, so a test must not depend on how fast it goes on (#368).

- **Wait for the thing, not for a time.** `tests/shell/waiting.h` has the ways: `rebuilt()` for the shapes, `ghostsAnswered()` for the ghosts and
  the messages of their panels, `drawnAnew()` for a new picture of the view and what the window says about it, `settleLayout()` for bars and rows
  that change size. A fixed wait belongs only where a test shows that something does *not* happen.
- **Measure positions after the layout has settled.** The hint bar can become higher when it offers other buttons, and the view or the sheet beside
  it gets smaller in a later round of events.
- **Judge a time by the shortest of a few runs.** `timing::best_within(limit, once)` in `tests/core/timing.h` repeats a measurement until one run
  holds the limit, at most 8 times. The limit is that of the requirement. Other programs only add to a time, and code that is too slow is so in
  every run. Each run has to do the work anew, with another value for example, so that no cache answers it.
- **A test that fails only now and then can be right.** Pictures that came late did take the parts of Test fit back together
  ([Test fit](test-fit.md)): that was a fault of the app. So was a count of the step pictures that was too high: some were
  drawn from old shapes and then again (#393).
- **Make the rare order of events happen on purpose.** Send the second change at the signal that the first has got as far as it must, not some
  milliseconds later; `viewport_step_views_test` does both.

To try a test under pressure on a Mac, start it with `taskpolicy -b`: it then runs on the slow cores and its files are written late.
A test of speed can rightly fail there, for those cores are slower than the computer that its limit is meant for: `shell.library_placing_test` does.

## What changes how the tests run

| Setting | Effect |
|---|---|
| `HACKCAD_LONG_TESTS=1` in the environment of `ctest` | Runs `clash_wishes.all_440` (all 440 seeded wishes, 261 clashes, every way out chosen; about 150 s); otherwise it is skipped. Every core test has the one label `core`, so no label picks it ([Rules of a sketch](sketch-rules.md#when-a-rule-clashes)) |
| `HACKCAD_REQUIRE_LINT=1` | `lint` fails instead of being skipped when clang-tidy 18 or later is missing |
| `tests/core/timing.h` | `timing::slower()`: how many times slower this computer runs than the Mac the limits were measured on (at least 1: the median of nine runs of a small calibration, which uses no code of HackCAD; #191). A limit set on that computer is multiplied by it in optimised builds; a part of the core that becomes slower still fails. Also the one place where a timed test learns how fast its build is: `timing::SIMULATOR` (iPadOS simulator: no time is judged), `timing::WEBASSEMBLY` (under Node a change waits 15 to 38 ms while another thread writes a file, #218) and `timing::SLOW_BUILD` (without optimisation, or with sanitizers). A bar that only the app's own speed can keep, such as the 5 ms of the autosave test, is kept in optimised builds and relaxed to half of a change that waits for its copy in the others; the test prints which bar it used ([Project files and recovery](files.md), [Smoke builds](smoke-builds.md)) |
| `ctest --preset mac-arm64` | Skipped on a Mac without the tools: `build.comment_report` (no Doxygen), `screen_clauses` (no docs worktree beside the clone), `lint` (no clang-tidy) |

## Adding a library

1. Write its entry in `docs/dependencies.md` on `main`.
2. Add it to `vcpkg.json`.
3. Add a `hackcad_find(...)` line in `cmake/HackCADLibraries.cmake`, and its name to `PACKAGES` in
   `tests/buildsystem/test_manifest.py`.
4. Link it `PRIVATE` to the target that needs it.

## Known limits

- All three presets have built on GitHub's computers, with Qt from vcpkg, up to 21 December 2026; no run has started since (#325), see [Automatic builds](ci.md). On Windows an installed
  Qt has not been tried; it must also be on `PATH` when the tests run.
- Linux needs many Ubuntu packages before vcpkg can build Qt; `tools/ci/linux_packages.sh` lists them. Some libraries
  compile with one job per processor whatever `VCPKG_MAX_CONCURRENCY` says: 18 jobs ran out of 8 GB of memory.
- `dependency_record` reads the licences of the libraries named in the manifest, not of those they pull in.
- vcpkg's macOS and Linux triplets with shared libraries are community triplets: Microsoft does not test them with
  every library.
- **A test with a time limit can still fail on a computer that is busy all the time.** The tight ones judge the shortest of a few runs (#368, see
  [Tests on a busy computer](#tests-on-a-busy-computer)); if one fails, run it alone before taking it for a fault.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The two presets of the smoke builds (audit, #402) |
