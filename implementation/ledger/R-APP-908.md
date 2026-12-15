---
requirement: R-APP-908
title: The core also builds for iPadOS and WebAssembly
status: partial
version: 0.2.0
date: 2026-12-14
issue: 12
---

# R-APP-908 — The core also builds for iPadOS and WebAssembly

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-14 | partial | #12 | Presets ios-arm64 (iPadOS simulator, unsigned) and wasm (Emscripten 7.0.5, threads, WebAssembly exceptions) build the core and its tests only; CI jobs ios and wasm with continue-on-error, test counts and the module size on the run page; HackCADCore.xcframework with macos-arm64, ios-arm64 and ios-arm64-simulator slices, called from Swift. Not met: on WebAssembly the three tests that start a second program are skipped or cut short, so not every core test passes there (C3, TC-2); the wasm build and TC-3 are not proven yet | [Smoke builds for iPadOS and WebAssembly](../narrative/architecture/smoke-builds.md), [Automatic builds](../narrative/architecture/ci.md) |
