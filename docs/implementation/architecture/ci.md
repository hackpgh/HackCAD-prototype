---
title: Automatic builds
---

# Automatic builds

What GitHub does with every push and pull request. It realizes A-BLD-1 and implements R-APP-904, R-APP-905 and R-APP-909.

**GitHub has started no run since 21 December 2026** (the last one was cancelled), and a run started by hand is refused with "Actions has been disabled for this repository". The published documentation site is made by a run too, so what is online is older than these pages. What was built after that has been built and tested on macOS on one computer only: not on Linux, Windows or the iPad, not by the sanitizers and not by the comparison of times. #325 collects what is to be checked when GitHub runs again. What this page says about GitHub is how the workflow is set up and what it showed on the dates given.

All five jobs passed for the first time on 14 December 2026, in run 49243158561. The last run for issues 1 to 9 and 145, 49416743667, passed on macOS, Windows and Linux.


## The jobs

```mermaid
flowchart TD
  push["Push or pull request"] --> build
  push --> sanitizers["sanitizers<br/><small>Linux, core only</small>"]
  push --> reports["reports<br/><small>Linux, core only</small>"]
  push --> benchmarks["benchmarks<br/><small>Linux, this version and the one before</small>"]
  subgraph build["build: each finishes on its own"]
    mac["mac-arm64"]
    linux["linux-x64"]
    win["win-x64"]
  end
  build --> results["Test results and pictures<br/>of the screens, 14 days"]
  sanitizers --> red["Red at any memory error"]
  reports --> page["Coverage and missing comments<br/>on the page of the run"]
  benchmarks --> times["Table of times on the page of the run,<br/>red when a case is slower twice"]
```

| Job | Computer | What it does |
|---|---|---|
| `mac-arm64`, `linux-x64`, `win-x64` | `macos-26`, `ubuntu-26.04`, `windows-2025` | Configures, builds and runs all tests with the preset of that name |
| `sanitizers` | `ubuntu-26.04` | Runs the tests labelled `core` with `HACKCAD_SANITIZE` |
| `reports` | `ubuntu-26.04` | Writes the two reports. A low number does not fail it; a failing test or a broken build does |
| `benchmarks` | `ubuntu-26.04` | Builds the benchmark programs of this version and of the one before, runs both and compares them; see [The comparison of times](#the-comparison-of-times) |

Two more jobs, `ios` and `wasm`, build only the core for the iPad simulator and for WebAssembly and may fail without
failing the run; see [Smoke builds for iPadOS and WebAssembly](smoke-builds.md).

A pushed tag `v1.2.3` also starts a second workflow, `release.yml`, which makes the packages of a version and publishes them;
see [Release packages](release.md).

The branches `docs` and `issues` do not contain the workflow, so a push to them starts none of this.

| File | What it does |
|---|---|
| `.github/workflows/ci.yml` | The jobs |
| `.github/actions/configure/action.yml` | What all jobs start with: packages, vcpkg, the cache, configuring |
| `tools/ci/get_vcpkg.sh` | Fetches vcpkg at the commit named in `vcpkg.json` |
| `tools/ci/linux_packages.sh` | Installs what vcpkg, the memory checks, the reports and the pictures need on Ubuntu |
| `tools/ci/msvc_environment.py` | On Windows, finds Visual Studio and passes its settings to the next steps |
| `cmake/HackCADChecks.cmake` | The options `HACKCAD_SANITIZE` and `HACKCAD_COVERAGE`, and where clang-tidy is for the test `lint` |
| `tools/coverage_report.py`, `tools/comment_report.py` | The reports |
| `tools/benchmarks.py` | Builds, runs and compares the benchmarks of two versions |

The download `screens-<preset>` has a picture of every built screen and a report of what is not built yet; see
[Screens and mockups](screens.md). The download `acceptance-<preset>` has the picture of every [tutorial step](acceptance.md), and for a
step whose picture differs from the accepted one also that one and a picture of the differences; the page of the run lists each
step with its verdict.

## The 3D view without a graphics device

GitHub's computers have no graphics device, so the processor draws: on Windows with WARP, which is part of Direct3D 12, on Linux with
lavapipe from `mesa-vulkan-drivers`. On Linux the tests run under `xvfb-run`, which gives them a display that nobody sees. Both jobs set
`HACKCAD_REQUIRE_GRAPHICS=1`, so the tests of the [3D view](viewport.md) fail there instead of being skipped. On macOS they are
skipped when the computer offers no Metal. The page of the run says what drew, how fast, and what was skipped.

`sanitizers` and `reports` build without Dawn. The first run of each build job after Dawn came builds it, 25 minutes of processor
time on a fast computer.

Run 49362065780 showed lavapipe at work on Linux and Metal on GitHub's Mac, whose screen has only 1024 × 768 pixels. Windows found no device
then. Since run 49374607812 it draws there too, with Microsoft's Basic Render Driver (WARP).

On Windows, Qt gives a test's output to a debugger when there is no console. `QT_FORCE_STDERR_LOGGING=1`, set in
`cmake/HackCADTests.cmake`, brings it into ctest's log.

## Compilers

HackCAD's own code is compiled with Clang everywhere: Apple's on macOS, `clang++` on Linux and `clang-cl` on Windows,
chosen by the presets. Visual Studio's own Clang is used when it is there, because its C++ library refuses a Clang that
is too old. vcpkg builds the libraries with GCC on Linux and Microsoft's compiler on Windows.

`clang-cl` reads `/W4` as `-Wall -Wextra`; `-Wpedantic` is added to it. `-Wmissing-designated-field-initializers` is
switched on by name for the other compilers that know it, because Apple's Clang does not have it in `-Wextra`: a field
left out of a designated initializer then stops the build on a Mac too.

Argument order is the other difference that shows only on one system: C++ leaves the order in which the arguments of a call are
evaluated open, and clang evaluates them from right to left when it compiles for Windows. Never read an object in one argument and
move it in another (`f(x.name(), std::move(x))`): look the value up before the call. Issue #24 was this: a sketch had no lines on Windows.

## The cache of built libraries

Qt is built by vcpkg here, so the first run on a system takes long. Its results are stored under

`vcpkg-<preset>-<baseline>-<hash of vcpkg.json>-<run>-<attempt>`

GitHub never changes a stored cache, hence the run number: a run that built something stores a new cache, and the next
run takes the newest that matches its preset, baseline and manifest, then its preset and baseline. vcpkg decides for
each library whether the stored build still fits. A run that built nothing stores nothing. Only the three
build jobs store; the other two need fewer libraries and would leave a smaller cache as the newest.

On Linux, x64 needs more libraries than ARM: vcpkg builds D-Bus with systemd support on x64 only, which adds libsystemd,
libmount, libxcrypt, libcap and others. A trial on an ARM computer therefore does not show what they need from Ubuntu.

| Build job | Nothing stored | Everything stored |
|---|---|---|
| `mac-arm64` | 1 h 41 min | under 2 min |
| `win-x64` | 2 h 45 min | about 2 min |
| `linux-x64` | not measured in one run; 40 min with Open CASCADE stored | just over 1 min |

## What has been proven on GitHub

| Test case | Result | Run |
|---|---|---|
| R-APP-904 TC-1, three jobs | Proven: a push that changed `src/core/title.cpp` started them, and all were green | 49265852183 |
| R-APP-904 TC-2, one system fails | Proven: only `win-x64` failed, and its JUnit file names `trial.fails_on_windows_only` | 49262036880 |
| R-APP-904 TC-3, warnings | Proven: `build.warnings` passed on all three systems | 49243158561 |
| R-APP-904 TC-4, the cache | Proven: after a change to a test only, all three build jobs restored the cache and built no library. With another baseline the key differed, nothing was restored and the libraries were built again; only the `reports` job was run to its end, so this was seen for the core's libraries, not for Qt | 49262036880, 49265862478 |
| R-APP-904 TC-5, pinned actions | Proven: the three tests passed on all three systems | 49243158561 |
| R-APP-905 TC-1, memory errors | Proven: only `sanitizers` failed, with both messages | 49262042126 |
| R-APP-905 TC-2, reports do not block | Proven: all jobs green with coverage at 2.4% and `core::untested` listed | 49265852183 |

`build.comment_report` is skipped on macOS, where Doxygen is not installed; it runs on Linux and Windows.

The test `lint` (clang-tidy, #185) is skipped where clang-tidy is missing or older than 18. The Linux job installs Ubuntu's
`clang-tidy` of the compiler's version before configuring and sets `HACKCAD_REQUIRE_LINT=1`, so there it fails instead of being
skipped. On a Mac it runs when Homebrew's `llvm` is installed; on Windows when LLVM's clang-tidy is on the PATH.

## The comparison of times

R-APP-909 and R-SKT-004 C2, #39; R-APP-024 TC-1, #141. Four benchmark programs measure what members feel; each is a program of its own, so nothing
else runs beside it, and writes `<build>/benchmarks/<case>.json` through `tests/benchmarks/record.h`:

| Case | Program | Median of | Budget |
|---|---|---|---|
| `sketch_drag_200` | `sketch_benchmark` | 300 drag steps of `sketch-200`, the best of up to 3 batches | 16 ms |
| `preview_extrude_200` | `preview_benchmark` | 100 previews of an extrude on a body of 200 faces | 100 ms |
| `rebuild_50` | `rebuild_benchmark` | 10 rebuilds of 50 steps from an empty cache | 1000 ms |
| `rebuild_50_first_step`, `rebuild_50_last_step` | `rebuild_benchmark` | 10 rebuilds after a change in the first or the last step | none, compared only |
| `orbit_choices_2m` | `orbit_benchmark` | 21 orbits of 120 frames round 2 million triangles: the choice of the lighter meshes, all frames of an orbit together | none, compared only |
| `orbit_levels_2m` | `orbit_benchmark` | 5 first moving frames of 2 million triangles, which make the lighter meshes | none, compared only |
| `section_drag_500k` | `orbit_benchmark` | 150 steps of a [section](section-view.md) dragged through 500,000 triangles: the cut faces and the choice of the meshes | none, compared only |

A budget is set for a recent Mac. The file holds it multiplied by `timing::slower()`, which times a fixed piece of work that
uses no code of HackCAD, so that GitHub's slower machines are held to the same measure. A build with sanitizers or without
optimisation writes no result.

The job `benchmarks` compares this version with the one before:

1. **Which version.** For a pull request the merge base with its target; for a push to `main` the commit before the push;
   for a push to another branch the merge base with `main`. When that is the commit itself, its parent. The page of the run
   names it. It is checked out with `git worktree` under the runner's temporary folder.
2. **Build.** Both are configured with `linux-x64` (optimised, `RelWithDebInfo`) without the window, and
   `tools/benchmarks.py build` builds only the benchmark programs that each version has.
3. **Run.** `tools/benchmarks.py run <old build> <new build>` runs each program of the old version, then the same of the new
   one. A case fails when its median is over its budget or more than 10% slower than before. When any case fails, all
   programs of both versions run a second time, and only a case that fails in both runs fails the job.
4. **Report.** The table goes on the page of the run: each case with both medians, the change, the budget and the verdict.
   A case the old version does not have is `new` and is held to its budget only; one the new version lost is an error.
   The download `benchmarks` holds the result files of both versions.

Proven on a Mac (R-APP-909 TC-3, without GitHub): a copy of the code with a sleep of 5 ms in `Drag::to` against this
version, both built here.

| Case | Before | Now | Change | Budget | Verdict |
|---|---|---|---|---|---|
| `sketch_drag_200` | 0.578 ms | 8.109 ms | +1303% | 16 ms | slower in both runs (+1303%, +1297%) |

The other four cases stayed within 2%.

To do the same on your computer, build a second copy of the code in its own folder and compare:

```sh
python3 tools/benchmarks.py build build/mac-arm64
python3 tools/benchmarks.py run <other copy>/build/mac-arm64 build/mac-arm64
```

## Doing the same on your computer

```sh
# Memory errors and undefined behaviour (Clang on macOS or Linux)
cmake --preset mac-arm64 -B build/asan -DHACKCAD_BUILD_SHELL=OFF -DHACKCAD_SANITIZE=ON
cmake --build build/asan && ctest --test-dir build/asan -L core

# Coverage
cmake --preset mac-arm64 -B build/coverage -DHACKCAD_BUILD_SHELL=OFF -DHACKCAD_COVERAGE=ON
cmake --build build/coverage && python3 tools/coverage_report.py build/coverage

# Missing comments; needs Doxygen
python3 tools/comment_report.py
```

## Reading the reports

- **Coverage** counts the lines of the library `hackcad_core`, not of the test program, so a file that no test touches
  counts as 0% instead of being left out.
- **Comments**: a comment counts only when Doxygen can tie it to the code. For a file, `@file` must stand on a line
  of its own; in `/** @file The app's name. */` Doxygen takes "The" for a file name.

## When a run fails

1. Open the run and the red job; the step that failed is open.
2. Tests: download `tests-<preset>` from the page of the run. `ctest.log` has the output, `junit.xml` the list.
3. A library that did not build: `library-logs-<preset>` has vcpkg's logs.

## Security

The workflow may only read the repository. The actions it uses are named by commit hash, not by tag, and have an entry in
`docs/dependencies.md`; `dependency_record` fails otherwise. Ubuntu and Homebrew packages are not pinned.
