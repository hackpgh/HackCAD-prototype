---
id: A-DRW-1
title: Drawing engine
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 12
level: component
realizes: [F-DRW-1, F-DRW-2, F-DRW-3, F-DRW-4, F-MACH-3, F-WOOD-5, F-WOOD-7]
hash: 19213a21516f
---

P1: provides: `layout(sheet, snapshot)` — flat graphics for one sheet, with any dimension whose reference was lost
P2: provides: projected, section, detail and isometric views, in first or third angle
P3: provides: dimension layout rules, in Guided and Standard label styles
P4: provides: hole table, thread callouts, datum labels, tolerance block and title block from model data
P5: provides: 1:1 templates — true-size outlines tiled over pages with a check square
U1: uses A-KERN-1 — hidden lines and section cuts
U2: uses A-EVAL-1 — shapes, hole features and model dimensions
U3: uses A-DOC-1 — sheet commands and document properties
K1: Sheets and exports MUST always use the Standard dimension style
K2: A view MUST update after a model change; a dimension whose edge is gone MUST be marked, not deleted
K3: View geometry MUST be at the sheet's scale within 0.01 mm on paper
