---
requirement: R-SKT-046
title: Marks and size labels give way where the sketch is too small to read
status: implemented
version: 0.12.7
date: 2026-12-21
issue: 307
---

# R-SKT-046 — Marks and size labels give way where the sketch is too small to read

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.12.7 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
| 0.12.3 | 2026-12-18 | implemented | #228 | Marks give way when the sketch is small on screen: markRoom thresholds and MarkRoom hysteresis (mark_room.h), SketchMarks::giveWay and placeSigns (no glyph over another, within 2 glyph boxes), selected and hovered shapes held through SketchPicks, HiddenMarks count in the hint bar (E14); viewport_marks_zoom_test TC-1..TC-5, also at 200 %; screen state small on screen | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
