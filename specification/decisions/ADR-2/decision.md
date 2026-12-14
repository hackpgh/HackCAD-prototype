---
id: ADR-2
title: A C++20 core behind a C interface
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 2
hash: ea7cda64a63c
---

D1: All model logic lives in one C++20 library behind a C interface that shells call in-process
O1: rejected: Rust over Open CASCADE — safer, but needs bindings to a huge C++ library and two toolchains on every target
O2: rejected: Rust with a Rust kernel — no Rust kernel does fillets and shells at CAD quality yet
O3: rejected: C# over a C++ core — a second runtime that the iPad and web builds cannot share, and still a C++ core
O4: rejected: a separate engine process — the Electron prototype's design; adds message passing and cannot run on iPad
C1: The core builds and passes its tests with no Qt, no display and no network
C2: Interface messages carry a schema version, and contract tests check every one of them
