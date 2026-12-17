---
id: R-APP-902
title: Core tests run with GoogleTest
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 902
source: [ADR-2, SRC-15#p58, SRC-17#p4]
constrained_by: [A-BLD-1, A-TEST-1]
requires: [R-APP-901]
hash: 6b0656b5210e
pins: [specification@0.10.28]
---

C1: A-TEST-1 MUST register every test of `hackcad_core` with ctest as a GoogleTest case with the label `core`
C2: A-TEST-1 MUST register every test that needs Qt with ctest as a Qt Test case with the label `shell`
C3: A-TEST-1 MUST check that `core::title()` returns `HackCAD` in a GoogleTest case that replaces the template's Qt Test case
C4: A-TEST-1 MUST run every registered test with `ctest --test-dir build` and return a non-zero code when one fails
C5: A-TEST-1 MUST provide a core test program that runs without a display and without Qt libraries installed
V1: `ctest --test-dir build -L core` passes on a machine with no Qt and no display, and a failing expectation fails the command
