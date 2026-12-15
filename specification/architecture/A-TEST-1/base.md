---
id: A-TEST-1
title: Acceptance test harness
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 27
level: component
realizes: [F-APP-5]
hash: 432a081950e0
---

P1: provides: step scripts — one test per tutorial step, named after the tutorial and step
P2: provides: window driver — finds controls by object name, sends real mouse and key events, waits for a rebuild to finish
P3: provides: state checks — model, parameters and history read through the C interface
P4: provides: capture and compare — window pictures with the viewport included, baselines per operating system, and a difference picture
P5: provides: benchmark runner and comparison with the previous version
U1: uses A-UI-1 — the window it drives
U2: uses A-API-1 — the state it checks
U3: uses A-REND-1 — viewport pixels for captures
U4: uses A-BLD-1 — test programs and CI
K1: A script MUST act through the user interface and MUST NOT change the model through the C interface
K2: A baseline MUST only change through the accept command, and the change MUST be visible in review
K3: Tutorial images MUST NOT be used as baselines
K4: The C interface SHOULD be fuzzed with random commands and damaged files in CI
<!-- file: prose.md -->
Proves that the app does what the tutorials say. Each tutorial step becomes a Qt Test script that clicks, drags and types in the real window, then asks the core whether the model is right (SRC-29#p1, SRC-29#p7). A stage is finished when its steps pass on macOS, Linux and Windows.

After each step the script captures the window. The first capture a person accepts becomes the baseline for that step and operating system, and later captures are compared with it inside a small tolerance. The tutorial pictures are drawings made before the app existed, so they are never compared (plan section 0).

Geometry is not judged by eye: core tests (GoogleTest) compare volumes, areas and counts with expected numbers, and exported files are read back and measured. Benchmarks watch the time budgets.
