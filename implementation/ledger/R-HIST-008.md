---
requirement: R-HIST-008
title: Show the history and roll it back
status: partial
version: 0.2.0
date: 2026-12-30
issue: 424
---

# R-HIST-008 — Show the history and roll it back

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | partial | #424 | C9: a double-click leaves the bar where it was; C10: an opened step and a tool with its pick take the keyboard in their first field, in every window. Still not met: C1 has no tool icons in the bar | [The history of a part](../narrative/architecture/history.md) |
| 0.2.0 | 2026-12-17 | partial | #32 | The history bar shows the steps of one part with name and key value; numbers are never used again; roll_back keeps the bar in the part and the file, one undo step; only steps before the bar are built; new steps go in at the bar; click rolls back, Roll to end returns; blue dot on a free sketch and its first step; Left, Right, Enter, Space. Not met: C1 has no tool icons; C6 a double-click on a step other than a sketch only shows where it is (#34); the test cases run with sketch, extrude and push-pull, as fillet and pattern do not exist | [The history of a part](../narrative/architecture/history.md), [Document store and C interface](../narrative/architecture/document.md) |
