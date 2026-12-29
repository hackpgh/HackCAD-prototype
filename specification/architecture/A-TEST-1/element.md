---
id: A-TEST-1
title: Acceptance test harness
status: active
version: pending
rev: 7
page: ARCH.1
slot: elements
order: 27
level: component
realizes: [F-APP-5]
hash: 836cc60f7bf3
refs: [A-API-1, A-BLD-1, A-REND-1, A-UI-1]
---

P1: provides: step scripts — one test per tutorial step, named after the tutorial and step (so far the tutorials S2, S7 and S8 and a sample)
P2: provides: window driver — finds controls by object name, sends real mouse and key events, waits for a rebuild to finish
P3: provides: state checks — model, parameters and history read through the C interface
P4: provides: capture and compare — window pictures with the viewport included, baselines per operating system, a difference picture, and `tools/baselines.py` to accept them
P5: provides: benchmark programs, and `tools/benchmarks.py` to build and run them for two versions and compare their medians
P6: provides: screen checks — every built screen is compared with the clauses of its design (`tests/shell/screens`, `tools/screen_clauses.py`), and the shell tests drive single widgets with real events
U1: uses A-UI-1 — the window it drives
U2: uses A-API-1 — the state it checks
U3: uses A-REND-1 — viewport pixels for captures
U4: uses A-BLD-1 — test programs and CI
K1: A script MUST act through the user interface and MUST NOT change the model through the C interface
K2: A baseline MUST only change through the accept command, and the change MUST be visible in review
K3: Tutorial images MUST NOT be used as baselines
K4: The C interface SHOULD be fuzzed with random commands and damaged files in CI
