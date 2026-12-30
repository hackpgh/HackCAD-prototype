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
<!-- file: prose.md -->
Turns a model into paper. It places projected, section and detail views of a part on a sheet, works out hidden lines through the kernel, lays out dimensions by drafting rules, and fills the title block, hole tables and thread callouts from the model (SRC-15#p11, SRC-15#p18).

The result is a flat list of lines, arcs, text and fills in millimetres, which the viewport draws and the exporters write; the two can therefore never differ. The same dimension layout (extension lines, stacked tiers, equal features dimensioned once) is used for sketches in the viewport and for sheets (SRC-15#p41). Sheets and exports always use the Standard style, whatever the user has chosen on screen.

Sheets hold no copies of geometry. When the model changes, views are recomputed; hidden-line results are cached per view (SRC-15#p52). The 0.01 mm limit on paper is assumed.
