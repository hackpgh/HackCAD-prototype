---
id: F-MACH-4
title: Mark as machined
status: active
version: 0.12.4
rev: 1
page: FEAT.MACH
slot: features
order: 4
source: [SRC-22#p8, SRC-22#p11, SRC-22#p22]
requires: [F-FEAT-1]
hash: b12f51ff7169
pins: [definition@0.8.0]
refs: [UC-1]
---

G1: On most parts only some faces need machining, and a model does not show which.
C1: Should: faces can be marked as machined, with the surface finish they need: Ra 0.8, 1.6, 3.2 (the default) or 6.3 µm, or a typed value above 0.
C2: Should: marked faces can be told apart at a glance, and the mark serves the casting, the CNC job and the drawing.
AC1: A member marks the plate's inner face, four boss faces and a bore in one action with finish Ra 3.2, and can see which faces are marked (UC-1) (SRC-22#p8, step 6).
AC2: The marks stay on their faces when the part is edited (UC-1).
AC3: The marked faces are the ones offered for machining allowance, and they carry the finish on the drawing (UC-1) (SRC-22#p11, step 9; SRC-22#p19, step 17).
