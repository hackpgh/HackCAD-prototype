---
id: A-DRW-1
title: Drawing engine
status: active
version: 0.21.4
rev: 1
page: ARCH.1
slot: elements
order: 12
level: component
realizes: [F-DRW-1, F-DRW-2, F-DRW-3, F-DRW-4, F-MACH-3, F-WOOD-5, F-WOOD-7]
hash: a60709e285f1
refs: [A-DOC-1, A-EVAL-1, A-KERN-1]
---

P1: provides: `layout(sheet, snapshot)` — flat graphics for one sheet, with any dimension whose reference was lost
P2: provides: projected, section, detail and isometric views, in first or third angle
P3: provides: dimension layout rules, in Guided and Standard label styles
P4: provides: hole table, thread callouts, datum labels, tolerance block and title block from model data
P5: provides: 1:1 templates — true-size outlines tiled over pages with a check square
P6: provides: marks on faces — the commands `mark_machined`, `unmark_machined`, `set_datum` and `remove_datum` and the view `machined_faces`, and the finish symbols, datum letters and geometric tolerance frames of a sheet
U1: uses A-KERN-1 — hidden lines and section cuts
U2: uses A-EVAL-1 — shapes, hole features and model dimensions
U3: uses A-DOC-1 — sheet commands and document properties
K1: Sheets and exports MUST always use the Standard dimension style
K2: A view MUST update after a model change; a dimension whose edge is gone MUST be marked, not deleted
K3: View geometry MUST be at the sheet's scale within 0.01 mm on paper
