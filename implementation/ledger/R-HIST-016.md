---
requirement: R-HIST-016
title: Show the finished part while its sketch is edited
status: implemented
version: 0.19.10
date: 2026-12-20
issue: 35
---

# R-HIST-016 — Show the finished part while its sketch is edited

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.10 | 2026-12-20 | implemented | #35 | Drags run at once with the rebuild left waiting (hc_execute_later, SketchPace), rebuilt 150 ms after the pointer rests and on release; Result / At this step switch in the banner (FinalResult, Viewport::setStandIn); old outline as dashed lost edges; last good solid stays. V1 frame times not measured; tests use a pocket in place of Shell. | [The history of a part](../narrative/architecture/history.md), [Rebuilding the model](../narrative/architecture/rebuilding.md) |
