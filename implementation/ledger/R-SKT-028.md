---
requirement: R-SKT-028
title: One Dimension tool picks the kind from the clicks
status: implemented
version: 0.10.15
date: 2026-12-19
issue: 270
---

# R-SKT-028 — One Dimension tool picks the kind from the clicks

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.15 | 2026-12-19 | implemented | #270 | A click right after the camera moved, before the view is drawn again, finds size labels where they are now: SketchMarks::find() and covers() lay the marks out again when the camera, view size, interface scale or device pixels changed since the last layout (keepUp()), so the Dimension tool no longer gives a pick on a shape to a stale label box (Linux CI, SCR-SKETCH-04); viewport_marks_zoom_test aClickFindsTheMarkWhereItIsNow | [Dimensions of a sketch](../narrative/architecture/dimensions.md) |
| 0.2.0 | 2026-12-16 | implemented | #24 | One tool reads the size from what is clicked and where the pointer is: length, width, height, distance, diameter, radius, angle, length of an arc. Before the click that places it, a ghost shows lines and value, and the hint bar says what can be clicked next. Then the value is typed on the label, with names, formulas and units; a clash opens the card | [Dimensions of a sketch](../narrative/architecture/dimensions.md) |
