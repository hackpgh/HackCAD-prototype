---
id: R-APP-908
title: The core also builds for iPadOS and WebAssembly
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 908
source: [ADR-2, SRC-17#p7, SRC-17#p8, SRC-17#p11, SRC-29#p7]
constrained_by: [A-BLD-1, A-API-1]
requires: [R-APP-904]
hash: 09f4037efb69
pins: [specification@0.5.0]
---

C1: A-BLD-1 MUST provide the presets `ios-arm64` and `wasm`, which build `hackcad_core` and its tests with `HACKCAD_BUILD_SHELL=OFF`
C2: A-BLD-1 MUST pack `HackCADCore.xcframework` with slices for macOS, iPadOS and the iPadOS simulator and with the C interface header
C3: A-API-1 and the rest of the core MUST pass all tests labelled `core` in the iPadOS simulator and, for the `wasm` preset, under Node
C4: A-BLD-1 MUST run the two jobs on every push and show a failure on the run without failing the workflow
C5: A-BLD-1 MUST report the size of the built `wasm` module in the job summary
V1: The run of a push lists both jobs with their test counts, and the framework can be called from Swift
<!-- file: TC-1.md -->
---
id: TC-1
title: The framework works from Swift
verifies: [C1, C2]
---

**Given** the `HackCADCore.xcframework` built by CI.
**When** a ten-line Swift test links it on macOS and in the iPadOS simulator and calls `hc_create` and `hc_destroy`.
**Then** both calls succeed, and `xcodebuild` lists the three slices `macos-arm64`, `ios-arm64` and `ios-arm64-simulator`.
<!-- file: TC-2.md -->
---
id: TC-2
title: The core suite passes on both targets
verifies: [C1, C3, C5]
---

**Given** a push with the full core test suite.
**When** the two smoke jobs run.
**Then** the simulator and Node runs report the same number of GoogleTest cases as the Linux job, all passed, and the `wasm` summary shows the module size in MB.
<!-- file: TC-3.md -->
---
id: TC-3
title: A smoke failure warns only
verifies: [C4]
---

**Given** a trial branch whose core calls a function that Emscripten does not have.
**When** it is pushed.
**Then** the `wasm` job is marked failed on the run, and the workflow as a whole is green.
<!-- file: prose.md -->
**Requirement.** CI builds the core, without the Qt app, for two targets that HackCAD will need after 1.0. For Apple devices it packs `HackCADCore.xcframework` with macOS, iPadOS and simulator versions, and runs the core tests in an iPad simulator. For the web it builds with Emscripten and runs the core tests under Node. Both are smoke builds: they show at once when a change would shut these targets out. They are not part of a stage's exit, so a failure is shown as a warning and does not turn the push red.

**Rationale.** Small iPad apps and a web version will use the same core (SRC-17#p2). Building them on every change is cheap insurance that they "never rot" (SRC-17#p11). On iPadOS the libraries are linked statically, which the review accepts because HackCAD's source is public (SRC-17#p6). The review's open point, the size of Open CASCADE as WebAssembly, is measured here.

**Verification.** CI produces both builds and runs the tests on both; a small Swift program calls the C interface from the framework.
