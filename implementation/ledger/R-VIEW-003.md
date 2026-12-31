---
requirement: R-VIEW-003
title: Highlight and select
status: implemented
version: 0.21.0
date: 2026-12-30
issue: 424
---

# R-VIEW-003 — Highlight and select

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-30 | implemented | #424 | C1: on a face an edge or corner gets at most a third of its width, so the middle of a narrow face is the face | [3D view](../narrative/architecture/viewport.md) |
| 0.21.0 | 2026-12-30 | implemented | #346 | A click exactly between two triangles of a face finds the face (C9) | [3D view](../narrative/architecture/viewport.md) |
| 0.21.0 | 2026-12-25 | partial | #268 | Audit #354: C9 is not met: a click exactly on a line between two triangles of a face, seen straight on without perspective, finds no face (#346); C1 to C8 as before. Built: The selection box is drawn with Shift + left drag and replaces the selection, left to right what is inside, right to left also what it crosses; a plain drag orbits instead (C6) | [3D view](../narrative/architecture/viewport.md) |
| 0.18.0 | 2026-12-19 | implemented | #268 | The selection box is drawn with Shift + left drag and replaces the selection, left to right what is inside, right to left also what it crosses; a plain drag orbits instead (C6) | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | implemented | #8 | The model tree, the 3D view, the timeline and all workspaces share one selection, so C7 is met. A drawing has nothing to show it on yet | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Search for faces, edges and vertices, hover and selection colours, Shift, double-click, dragged boxes drawn on whole pixels, one Selection object. Passed on macOS, Windows and Linux (the last two drawing with the processor). Not met: C7, because no tree, timeline or second workspace exists to share the selection with | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Search for faces, edges and vertices, hover and selection colours, Shift, double-click, dragged boxes, one Selection object. Passed on macOS; Linux and Windows not run yet. Not met: C7, because no tree, timeline or second workspace exists to share the selection with | [3D view](../narrative/architecture/viewport.md) |
