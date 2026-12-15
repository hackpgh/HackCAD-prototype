---
requirement: R-APP-907
title: Window pictures are compared with accepted baselines
status: implemented
version: 0.6.1
date: 2026-12-14
issue: 10
---

# R-APP-907 — Window pictures are compared with accepted baselines

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.6.1 | 2026-12-14 | implemented | #10 | Pictures of the window with the 3D view after each step, compared with accepted pictures per system and setup (0.1%, or 64 pixels in a 32 x 32 square, beyond 8 of 255); new, baseline and difference pictures kept and offered by CI; not accepted and not comparable steps listed and passing; tools/baselines.py accept and report; README. The first 15 baselines (step 1 of S2, S7 and S8 and the two sample steps, on macOS, Linux and Windows) were accepted after the developer agreed, from run 49431852921; run 49440676075 compared all of them and found them the same | [Tutorial steps as tests](../narrative/architecture/acceptance.md) |
| 0.2.0 | 2026-12-14 | partial | #10 | Pictures of the window with the 3D view after each step, compared with accepted pictures per system and setup (0.1%, or 64 pixels in a 32 x 32 square, beyond 8 of 255); new, baseline and difference pictures kept and offered by CI; not accepted and not comparable steps listed and passing; tools/baselines.py accept and report; README. Not met: no baselines are accepted yet, so C2-C4 guard nothing in CI until the first are accepted | [Tutorial steps as tests](../narrative/architecture/acceptance.md) |
