---
requirement: R-VIEW-015
title: Icon buttons under the corner widget
status: implemented
version: 0.10.1
date: 2026-12-15
issue: 175
---

# R-VIEW-015 — Icon buttons under the corner widget

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.1 | 2026-12-15 | implemented | #175 | C11 now has its test (R-VIEW-015 TC-3 in viewport_buttons_test): at 1280 x 800 and 100 % the four buttons together stay within 10 % of the width and 5 % of the height of the 3D view, with the view cube and with the axis widget. C1 to C10 hold as before. Names not yet heard with a screen reader; on macOS Tab reaches the buttons only with the system's keyboard navigation on | [3D view](../narrative/architecture/viewport.md) |
| 0.10.1 | 2026-12-15 | partial | #168 | Audit (#168): C1 to C10 hold as before (floor grid halo is 0.7 px). C11, the size of the row within 10 % of the width and 5 % of the height of the view at 1280 x 800, has no test yet (TC-3, issue #175) | [3D view](../narrative/architecture/viewport.md) |
| 0.10.0 | 2026-12-15 | implemented | #165 | The projection button shows a floor grid: four lines each way, narrowing from 14 to 7 px in perspective and a flat, even 14 by 10 px grid in orthographic, drawn 1 px thin on whole pixels so that the lines stay apart at 16 px, with a thinner halo (0.7 px) that does not fill the gaps. Its tooltips are the plainer words of SCR-SHELL-06.E2, in two lines so that they fit the screen at 200 %, without the O while a sketch is open; accessible names unchanged. Tooltips are now kept inside the screen sideways too. Names not yet heard with a screen reader | [3D view](../narrative/architecture/viewport.md) |
| 0.9.2 | 2026-12-15 | implemented | #163 | One row of four icon buttons, 24 by 24 px, right under the view cube or axis widget: the switch, Pan, Orbit and the projection; no words, and no frame until pointed at, focused or on; a halo keeps the pictures at 3:1 over the model in three themes; tooltips by pointer and by Tab, off the row, without the O while a sketch is open. Names not yet heard with a screen reader; on macOS Tab reaches the buttons only with the system's keyboard navigation on | [3D view](../narrative/architecture/viewport.md) |
| 0.9.0 | 2026-12-15 | implemented | #163 | One row of four icon buttons, 24 by 24 px, right under the view cube or axis widget: the switch, Pan, Orbit and the projection; no words, and no frame until pointed at, focused or on; a halo keeps the pictures at 3:1 over the model in three themes; tooltips by pointer and by Tab, under the row, without the O while a sketch is open. Names not yet heard with a screen reader; on macOS Tab reaches the buttons only with the system's keyboard navigation on | [3D view](../narrative/architecture/viewport.md) |
