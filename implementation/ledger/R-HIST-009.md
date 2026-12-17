---
requirement: R-HIST-009
title: Reorder and suppress steps
status: implemented
version: 0.2.0
date: 2026-12-17
issue: 32
---

# R-HIST-009 — Reorder and suppress steps

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-17 | implemented | #32 | What each step needs is read from its settings (view history); move_steps refuses a step before one it needs and names both and what is used; suppress_steps keeps all settings, steps that need it fail with '... is suppressed'; one undo step each, chosen steps together; red insertion mark with the reason in the hint bar, grey struck-through suppressed steps, link marks on hover. The test cases run with sketch, extrude and push-pull, as fillet, hole and shell do not exist | [The history of a part](../narrative/architecture/history.md), [Document store and C interface](../narrative/architecture/document.md) |
