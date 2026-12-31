---
id: R-VIEW-003
title: Highlight and select
status: active
version: pending
rev: 4
page: REQ.VIEW
slot: reqs
order: 3
source: [SRC-45, SRC-41, F-VIEW-1.AC16, F-VIEW-1.AC2, F-VIEW-1.C3, SRC-16#p5, SRC-16#p6, SRC-16#p8]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.I5, UXR-SHELL-002.C1, UXR-SHELL-002.C2]
requires: [R-VIEW-001]
hash: dedc1464472a
refs: [A-REND-1, A-UI-1]
pins: [specification@0.21.4]
---

C1: A-REND-1 MUST find the face, edge or vertex under the pointer, preferring a vertex and then an edge within 6 px over a face, but on a narrow face within no more than a third of its width from each side.
C2: A-UI-1 MUST highlight that item in light blue with a thin outline within 50 ms of the pointer stopping.
C3: A-UI-1 MUST select on click exactly the highlighted item, replacing the selection, and show it in blue with a thicker outline.
C4: A-UI-1 MUST add or remove an item with Shift+click, and clear the selection with a click on empty space or Esc.
C5: A-UI-1 MUST select with a double-click the chain of tangent edges of an edge, or the whole body of a face.
C6: A-UI-1 MUST draw a selection box with a left drag while Shift is held, and select, replacing the selection, with a box drawn from left to right the bodies entirely inside it, and with one drawn from right to left also those it crosses.
C7: A-UI-1 MUST keep one selection for the document that tree, viewport, timeline and all workspaces share.
C8: A-UI-1 MUST take an item out of the selection when its body is removed or another project is opened.
C9: A-REND-1 MUST find the face also when the pointer is exactly on a line or a corner where triangles of its mesh meet, with and without perspective.
V1: What is highlighted before a click is what is selected after it.
