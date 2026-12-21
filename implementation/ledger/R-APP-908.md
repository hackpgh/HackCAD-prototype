---
requirement: R-APP-908
title: The core also builds for iPadOS and WebAssembly
status: partial
version: 0.10.15
date: 2026-12-21
issue: 307
---

# R-APP-908 — The core also builds for iPadOS and WebAssembly

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.15 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Smoke builds for iPadOS and WebAssembly](../narrative/architecture/smoke-builds.md) |
| 0.2.0 | 2026-12-16 | partial | #158 | Open CASCADE, the core and its tests build for WebAssembly, by a two-line patch of Open CASCADE for that preset only; threads stay; a lock of a file is held there too; the module has 6.9 MB without debug information; the run page names the failed and skipped tests. Under Node on a Mac 515 of 520 tests pass, 3 are skipped because no second program can run, and 2 fail only because macOS answers the deletion of a folder differently from Linux. Not met: C3 and TC-2, because of the three skipped tests; not yet seen in CI, and TC-3 is not proven | [Smoke builds for iPadOS and WebAssembly](../narrative/architecture/smoke-builds.md) |
| 0.2.0 | 2026-12-14 | partial | #12 | Presets ios-arm64 (iPadOS simulator, unsigned) and wasm (Emscripten 7.0.5, threads, WebAssembly exceptions) build the core and its tests only; CI jobs ios and wasm with continue-on-error, test counts and the module size on the run page; HackCADCore.xcframework with macos-arm64, ios-arm64 and ios-arm64-simulator slices, called from Swift. Not met: on WebAssembly the three tests that start a second program are skipped or cut short, so not every core test passes there (C3, TC-2); the wasm build and TC-3 are not proven yet | [Smoke builds for iPadOS and WebAssembly](../narrative/architecture/smoke-builds.md), [Automatic builds](../narrative/architecture/ci.md) |
