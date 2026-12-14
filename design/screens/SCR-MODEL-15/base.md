---
id: SCR-MODEL-15
title: Print features
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-12]
satisfies: [F-FEAT-12.AC1, F-FEAT-12.AC2, F-FEAT-12.AC3, F-FEAT-12.AC4]
source: [SRC-18#p33, SRC-24#p9, SRC-24#p19]
hash: cc96fecc0338
pins: [definition@0.2.0]
---

E1: Snap fit | Body with hook, Body with catch, Number, Width, Overlap, Clearance | hooks are placed along the shared edge and can be dragged.
E2: Living hinge | Body 1, Body 2, Thickness, Gap | the strip spans the edge the bodies share.
E3: Spring | Moving body, Fixed body, Type "Zigzag flexure", Turns, Travel, Clearance | shown compressed and released.
E4: Diffuser | Opening edge, Thickness, Inset, Material | makes a new translucent body.
E5: Why line | one sentence under each suggested value | "0.4 mm: print-in-place gap for this printer".
E6: Test fit | button beside Clearance | as in SCR-MODEL-09.
S1: one body picked: the hint bar says "Now click the body it moves against".
S2: too thin: red ghost, "Thinnest this printer can make is 0.4 mm".
S3: no room for the travel: red ghost, "The spring needs 12 mm more room for this travel".
S4: opening not closed: "Pick the edge of a closed opening".
I1: entry: the Print features group on the toolbar.
I2: dragging in the viewport moves hooks or the spring along the edge.
A1: sizes are listed as text as well as in the picture.
<!-- file: prose.md -->
Four small mechanisms with one layout: what is joined, how it moves, and the gap.
