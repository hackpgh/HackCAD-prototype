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
