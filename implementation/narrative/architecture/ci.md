---
title: Automatic builds
---

# Automatic builds

What GitHub does with every push and pull request. It realizes A-BLD-1 and implements R-APP-904 and R-APP-905.

!!! warning "Not yet green"
    In the first run on GitHub, on 14 December 2026, `reports` passed and `linux-x64` stopped while building Qt's
    libraries: the Ubuntu package `libltdl-dev` was missing. It has been added, but no run has confirmed it yet. The
    failed job did store the libraries it had built, Open CASCADE among them.

## The jobs

```mermaid
flowchart TD
  push["Push or pull request"] --> build
  push --> sanitizers["sanitizers<br/><small>Linux, core only</small>"]
  push --> reports["reports<br/><small>Linux, core only</small>"]
  subgraph build["build: each finishes on its own"]
    mac["mac-arm64"]
    linux["linux-x64"]
    win["win-x64"]
  end
  build --> results["Test results, 14 days"]
  sanitizers --> red["Red at any memory error"]
  reports --> page["Coverage and missing comments<br/>on the page of the run"]
```

| Job | Computer | What it does |
|---|---|---|
| `mac-arm64`, `linux-x64`, `win-x64` | `macos-26`, `ubuntu-26.04`, `windows-2025` | Configures, builds and runs all tests with the preset of that name |
| `sanitizers` | `ubuntu-26.04` | Runs the tests labelled `core` with `HACKCAD_SANITIZE` |
| `reports` | `ubuntu-26.04` | Writes the two reports. A low number does not fail it; a failing test or a broken build does |

The branches `docs` and `issues` do not contain the workflow, so a push to them starts none of this.

| File | What it does |
|---|---|
| `.github/workflows/ci.yml` | The jobs |
| `.github/actions/configure/action.yml` | What all jobs start with: packages, vcpkg, the cache, configuring |
| `tools/ci/get_vcpkg.sh` | Fetches vcpkg at the commit named in `vcpkg.json` |
| `tools/ci/linux_packages.sh` | Installs what vcpkg, the memory checks and the reports need on Ubuntu |
| `tools/ci/msvc_environment.py` | On Windows, finds Visual Studio and passes its settings to the next steps |
| `cmake/HackCADChecks.cmake` | The options `HACKCAD_SANITIZE` and `HACKCAD_COVERAGE` |
| `tools/coverage_report.py`, `tools/comment_report.py` | The reports |

## Compilers

HackCAD's own code is compiled with Clang everywhere: Apple's on macOS, `clang++` on Linux and `clang-cl` on Windows,
chosen by the presets. Visual Studio's own Clang is used when it is there, because its C++ library refuses a Clang that
is too old. vcpkg builds the libraries with GCC on Linux and Microsoft's compiler on Windows.

`clang-cl` reads `/W4` as `-Wall -Wextra`; `-Wpedantic` is added to it.

## The cache of built libraries

Qt is built by vcpkg here, so the first run on a system takes long. Its results are stored under

`vcpkg-<preset>-<baseline>-<hash of vcpkg.json>-<run>-<attempt>`

GitHub never changes a stored cache, hence the run number: a run that built something stores a new cache, and the next
run takes the newest that matches its preset, baseline and manifest, then its preset and baseline. vcpkg decides for
each library whether the stored build still fits. A run that built nothing stores nothing. Only the three
build jobs store; the other two need fewer libraries and would leave a smaller cache as the newest.

On Linux, x64 needs more libraries than ARM: vcpkg builds D-Bus with systemd support on x64 only, which adds libsystemd,
libmount, libxcrypt, libcap and others. A trial on an ARM computer therefore does not show what they need from Ubuntu.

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
