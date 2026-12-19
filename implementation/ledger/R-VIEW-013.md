---
requirement: R-VIEW-013
title: Pan and Orbit buttons
status: implemented
version: 0.9.0
date: 2026-12-19
issue: 268
---

# R-VIEW-013 — Pan and Orbit buttons

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.9.0 | 2026-12-19 | implemented | #268 | While Pan or Orbit is on, Option (Alt) + left drag pans, as it does without them (C8, SCR-SHELL-06.I9) | [3D view](../narrative/architecture/viewport.md) |
| 0.9.0 | 2026-12-15 | implemented | #163 | Pan and Orbit are icon buttons in the row under the corner widget, with the gesture in their tooltips; what they do is as before | [3D view](../narrative/architecture/viewport.md) |
| 0.8.5 | 2026-12-15 | implemented | #153 | Buttons Pan and Orbit under the view cube: the left button pans or orbits while one is on, with nothing selected, box-selected or lit; hand and turning arrows as pointers; the hint bar says how to stop; a second click, the other button, Esc (which keeps the selection), a tool, another workspace or another project ends it; the cube, the projection, the middle button, scrolling and Option (Alt) with a left drag keep working. Tested with made events; names and states not yet heard with a screen reader. The corner widget switch comes with #154 | [3D view](../narrative/architecture/viewport.md), [Window and projects](../narrative/architecture/window.md) |
