---
requirement: R-DRW-002
title: Projected views with hidden lines
status: partial
version: 0.2.0
date: 2026-12-30
issue: 419
---

# R-DRW-002 — Projected views with hidden lines

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | partial | #419 | Views made on several threads at once: the plane that Open CASCADE makes on first use is made once before the first operation (kernel::ready in guarded), and the outlines of faces are searched for one view at a time (find_outlines), so the app no longer crashes there and no outline is lost; first_use_test starts a new process for every try. Section and detail views and the view label are as recorded elsewhere | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-22 | partial | #67 | kernel::hidden_lines (Open CASCADE HLR, TKHLR): visible and hidden edges, true circles and arcs, outlines of round faces, smooth edges only when asked; drawing::tidied merges pieces; axes of round faces; lines kept by the keys of the bodies and the view's settings, so only changed views are computed again; reference bodies left out unless asked; projected views stay in line with their parent unless dragged with Alt, which frees them, and move_view moves the views in line; SheetPaper draws them; drawing_test TC-1 to TC-3, C6, hidden_lines_test, drawing_sheets_test TC-4. Section and detail views and the view label are not built | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-22 | partial | #67 | kernel::hidden_lines (Open CASCADE HLR, TKHLR): visible and hidden edges, true circles and arcs, outlines of round faces, smooth edges only when asked; drawing::tidied merges pieces; axes of round faces; lines kept by the keys of the bodies and the view's settings, so only changed views are computed again; reference bodies left out unless asked; projected views stay in line with their parent unless freed (Shift), move_view moves the views in line; SheetPaper draws them; drawing_test TC-1 to TC-3, C6, hidden_lines_test, drawing_sheets_test TC-4. Section and detail views and the view label are not built | [Drawing sheets](../narrative/architecture/drawings.md) |
