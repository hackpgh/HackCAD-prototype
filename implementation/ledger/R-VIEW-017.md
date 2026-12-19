---
requirement: R-VIEW-017
title: Bring a chosen step into view
status: implemented
version: 0.19.0
date: 2026-12-19
issue: 271
---

# R-VIEW-017 — Bring a chosen step into view

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.0 | 2026-12-19 | implemented | #271 | Choosing steps (a click or the arrow keys in the history bar, Roll back to here, Roll to end, the rollback bar dropped after a step, rows in the model tree) brings their area to the middle of the 3D view after the rebuild: a sketch's curves, the faces a feature changed, else the part's box; nothing moves when the area is near the middle and inside the margin; the camera pans and only backs off, keeping direction, tilt and projection, in the eased 200 ms jump, at once with less motion; the member's own move stops it; hover and the Split view's left side do not move it. The arrow keys in the history bar now roll back as a click does. Tested with made events on macOS; the 300 ms is checked in optimised builds only | [3D view](../narrative/architecture/viewport.md), [The history of a part](../narrative/architecture/history.md) |
