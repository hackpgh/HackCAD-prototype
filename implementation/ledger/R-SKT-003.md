---
requirement: R-SKT-003
title: Dragging moves geometry only where its rules allow
status: implemented
version: 0.2.0
date: 2026-12-15
issue: 13
---

# R-SKT-003 — Dragging moves geometry only where its rules allow

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-15 | implemented | #13 | Drag moves a point to the pointer or as near as the rules allow with a sparse Newton step and a projected step, PlaneGCS as fallback; 10,000 random drags keep rules and shapes; drag_sketch steps in one group are one undo step | [Sketch solver](../narrative/architecture/sketch-solver.md) |
