---
title: Smoke builds for iPadOS and WebAssembly
---

# Smoke builds for iPadOS and WebAssembly

The core, without a window, built for the iPad and for the browser on every push, so that the iPad app (S17) and the
web app (S18) stay possible while they wait. It realizes A-BLD-1 and implements R-APP-908; it is the second half of the
[automatic builds](ci.md). Neither job builds the Qt window or Dawn.

## The presets

| Preset | Target | Libraries (vcpkg triplet) | Tests run by |
|---|---|---|---|
| `ios-arm64` | The iPadOS simulator on Apple silicon, unsigned | `arm64-ios-simulator-release` | `tools/ci/simulator.sh`: `xcrun simctl spawn` in a booted simulator |
| `wasm` | WebAssembly with Emscripten 7.0.5, threads and WebAssembly exceptions | `wasm32-emscripten-threads`, ours, in `cmake/triplets/` | Node, which Emscripten names as the emulator |

Both set `HACKCAD_BUILD_SHELL=OFF`; their test presets run only the tests labelled `core`. The `build.*` tests of the
build system are left out when cross-compiling (`tests/CMakeLists.txt`): they need the host's compiler and Python.

`cmake/HackCADSmoke.cmake` holds what only these builds need:

- When cross-compiling, GoogleTest lists a program's tests when ctest runs them (`PRE_TEST`), through the emulator,
  instead of after linking, with a limit of 120 s for that listing (`DISCOVERY_TIMEOUT`, for all presets; CMake's 5 s
  was too short for the first start of a program in the simulator on GitHub's Mac, which failed the ios job before
  any test ran, #12). The ios job's other steps (`simctl bootstatus`, the Swift program) have no limit of their own.
- Times are printed but not judged in the simulator: its processor and disk are those of the Mac it shares with other
  work, so they say nothing about an iPad. `tests/core/timing.h` is the one place that knows this (`timing::SIMULATOR`)
  and whether the build has sanitizers or no optimisation (`timing::SLOW_BUILD`). It is used by the autosave, the 500
  parameters, the folder that does not answer, the sketch benchmark and the picking of 500,000 triangles. Whatever else
  these tests check is checked in the simulator too, and they pass rather than skip there. A new timed core test uses it.
- Emscripten: `-pthread -fwasm-exceptions` for everything, ours and the libraries, because a build with shared memory
  refuses objects without atomics and Open CASCADE throws. Test programs get `PROXY_TO_PTHREAD` (`main` off the main
  thread, so it can wait for others), `NODERAWFS` (the real files of the computer, for the temporary folders of the
  file tests) and `EXIT_RUNTIME`.
- Emscripten: `hackcad_core_module`, the core linked into a module that exports every `hc_` function of
  `include/hackcad/hc_api.h` and of `hc_library.h`, which it includes. `cmake/HackCADSmoke.cmake` reads the names out of the
  two files it lists: a further header of declarations is added to that list. Its size is the one reported. It is linked without debug information (`-g0`), which was
  nine tenths of the file.

## What WebAssembly needs of its own

- **Open CASCADE with two more lines.** Two files of 8.0.1 use `std::mutex` and `std::lock_guard` without including `<mutex>`,
  which fails with Emscripten's standard library and not with those of the other systems. `cmake/ports-wasm/opencascade` is vcpkg's port with one more
  patch. Only the preset `wasm` names that folder (`VCPKG_OVERLAY_PORTS`), so no other system builds its libraries again;
  `build.manifest` checks that. The entry in `docs/dependencies.md` says when to drop it. All 5606 build steps of Open CASCADE
  then pass, and PlaneGCS and GoogleTest need no change.
- **Threads stay.** The core [rebuilds on a thread of its own](rebuilding.md) there as everywhere, and no code of the rebuild
  knows of WebAssembly. The tests of the worker, of small stacks (512 KB) and of the kernel on several threads pass under Node.
  The price is that a web page needs COOP and COEP headers.
- **Locks of files.** Emscripten's `flock` always succeeds and holds nothing, so a project that is open counted as left
  behind by a crash. `disk::Lock` (`src/core/disk.cpp`), the only place that knows, keeps a list of what the module holds.
  It does not know of a second module: two browser tabs with the same files will need the browser's own locks (S18).

All triplets of the smoke builds are release-only, which halves the time vcpkg needs for Open CASCADE.

## The jobs

| Job | Computer | What it does |
|---|---|---|
| `ios` | `macos-26` | Configures `ios-arm64` and the two other slices, starts an iPad simulator, builds, runs the core tests in it, packs `HackCADCore.xcframework` and calls it from Swift |
| `wasm` | `ubuntu-26.04` | Fetches the pinned Emscripten SDK, configures and builds `wasm`, runs the core tests under Node |

Both have `continue-on-error: true`: a failure shows as a red job on the run while the workflow stays green
(R-APP-908 C4). `build.workflow` refuses `continue-on-error` anywhere else. The page of the run gets, from
`tools/ci/smoke_summary.py`, the number of tests and how they ended, the names of those that failed or were skipped, and for `wasm` the size of
`hackcad_core_module.wasm` in MB.

The libraries are cached as in the other jobs, under the preset's name (`vcpkg-ios-arm64-…`, `vcpkg-wasm-…`). The
`ios` cache also holds the libraries of the two other slices: the configure action runs its `more` command
(`tools/ci/xcframework.sh configure`) before it stores. The Emscripten SDK is cached under the hash of
`tools/ci/get_emsdk.sh`, which pins version 7.0.5 and the commit of its tag.

## HackCADCore.xcframework

`tools/ci/xcframework.sh pack` builds `hackcad_core` for three slices, merges each with the static libraries the core
links (the Open CASCADE toolkits) into one static library (`libtool -static`), and packs them with `include/hackcad`
and a module map (`tests/swift/module.modulemap`) into `build/HackCADCore.xcframework`.

The script names no library. At configure time `cmake/HackCADLibraryList.cmake` writes
`<build folder>/hackcad_core_libraries.txt`: one line for each library that `hackcad_core` and the kernel adapter link,
directly or through another library, as `merge <file>`, `separate <file>` or `shared <file>`. A new library is
merged in with no change to the script. PlaneGCS (LGPL) is the one listed `separate`
(`HACKCAD_SEPARATE_LIBRARIES`): it is not folded into the core's library but packed on its own, per slice, as
`build/planegcs.xcframework` without headers, and the Swift program's link line adds it. These slices come from static
triplets, so it is a static library here (the desktop builds make it a shared one); no run path is needed. The script
stops with a message when a listed file is missing from the build, when the list is missing (configure first), or when
a library is `shared`, which a slice cannot hold.

| Slice | Build folder | Triplet |
|---|---|---|
| `ios-arm64-simulator` | `build/ios-arm64` | `arm64-ios-simulator-release` |
| `ios-arm64` | `build/ios-arm64-device` | `arm64-ios-release` |
| `macos-arm64` | `build/mac-arm64-static` | `arm64-osx-release` |

`tests/swift/smoke.swift` imports `HackCADCore`, calls `hc_create` and `hc_destroy`, and is compiled and run on the
Mac and in the simulator (built for the simulator's SDK version, so that is its minimum system). The device
slice is only built; nothing is signed.

Open CASCADE is LGPL and linked statically here, which the desktop builds never do. Nothing of these builds is
shipped; the iPad and web apps must settle this before they are (see `docs/dependencies.md`).

## Differences from the specification

- On WebAssembly no second program can be started, so the three tests that start one are skipped there, each by name on the
  page of the run: `session.a_second_window_is_not_a_crash`, `session.killed_at_a_random_moment` and
  `files.a_killed_save_harms_nothing`. The count of tests is the same as on Linux, but not all of them pass: C3 and TC-2
  are met only in part. Whether the requirement may except them is an open question for the developer.

## What has been proven

| Test case | Result |
|---|---|
| R-APP-908 TC-1, the framework from Swift | Proven on a Mac with Xcode: three slices `ios-arm64`, `ios-arm64-simulator`, `macos-arm64`; the Swift program printed `hc_create and hc_destroy ok` on the Mac and in an iPad simulator of iOS 27.2 |
| R-APP-908 TC-2, the same tests as Linux | iPadOS: 143 core tests in the simulator, all passed, none skipped: the same 143 as the desktop. WebAssembly: 520 core tests under Node on a Mac: 515 passed, 3 skipped (above), 2 failed, `hc_api.a_project_that_was_left_behind` and `session.recovery_data_goes_when_it_is_not_needed`. Those two fail because macOS answers the deletion of a folder with another error than Linux, which Emscripten's C library expects; with Linux's answer put in by hand they pass. Not yet seen on GitHub's Linux |
| R-APP-908 TC-3, a failing smoke job leaves the run green | Not run: needs a trial branch on GitHub |

Locally, with the libraries already built, `ios-arm64` configured in 4 minutes (Open CASCADE for the simulator, release only),
built in 6 seconds and tested in 52 seconds; the two other slices took 9 minutes to configure and pack.

`wasm` on the same kind of computer: Open CASCADE took 3.2 minutes to build and all six libraries came back from the cache in 1.5
seconds; the tests took 157 seconds. `hackcad_core_module.wasm` has 6.9 MB. 50 steps rebuild in 1071 ms, against 773 in the
desktop build.

## Doing the same on your computer

```sh
# iPadOS simulator (Xcode); the simulator to run in, or the one that is booted
export HACKCAD_SIMULATOR=$(python3 tools/ci/boot_simulator.py)
cmake --preset ios-arm64 && cmake --build --preset ios-arm64 && ctest --preset ios-arm64
tools/ci/xcframework.sh configure && tools/ci/xcframework.sh pack

# WebAssembly: the SDK in a folder of your choice
eval "$(tools/ci/get_emsdk.sh ~/emsdk | sed 's/^/export /')"
cmake --preset wasm && cmake --build --preset wasm && ctest --preset wasm
```

The SDK's own scripts need Python 3.10 or newer; on a Mac whose `python3` is older, name one in `EMSDK_PYTHON` first. Two tests fail
under Node on a Mac and not for a fault of the core (see TC-2 above).

`boot_simulator.py` creates a simulator named "HackCAD iPad"; delete it with `xcrun simctl delete "HackCAD iPad"`.
