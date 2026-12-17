---
requirement: R-HIST-011
title: Draw a picture of every step
status: partial
version: 0.2.0
date: 2026-12-17
issue: 33
---

# R-HIST-011 — Draw a picture of every step

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-17 | partial | #33 | Pictures of the steps: view step_shapes (read apart) and hc_fetch_shape_mesh in the core; StepPictures draws 160 x 110 off-screen with one camera fitted to the finished part, changed faces in orange, cached by step key, camera, size and theme, none during a rebuild, those in sight first, old picture with a wheel; TimelineStep shows them at 128 x 88 with the failed and not built frames; Show/Hide pictures button at the end of the bar (C8 as corrected). Not met: C5 waits for no preview job, as there are none yet | [The history of a part](../narrative/architecture/history.md), [Document store and C interface](../narrative/architecture/document.md) |
