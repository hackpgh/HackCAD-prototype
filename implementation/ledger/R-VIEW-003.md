---
requirement: R-VIEW-003
title: Highlight and select
status: implemented
version: 0.4.3
date: 2026-12-14
issue: 8
---

# R-VIEW-003 — Highlight and select

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.4.3 | 2026-12-14 | implemented | #8 | The model tree, the 3D view, the timeline and all workspaces share one selection, so C7 is met. A drawing has nothing to show it on yet | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Search for faces, edges and vertices, hover and selection colours, Shift, double-click, dragged boxes drawn on whole pixels, one Selection object. Passed on macOS, Windows and Linux (the last two drawing with the processor). Not met: C7, because no tree, timeline or second workspace exists to share the selection with | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Search for faces, edges and vertices, hover and selection colours, Shift, double-click, dragged boxes, one Selection object. Passed on macOS; Linux and Windows not run yet. Not met: C7, because no tree, timeline or second workspace exists to share the selection with | [3D view](../narrative/architecture/viewport.md) |
