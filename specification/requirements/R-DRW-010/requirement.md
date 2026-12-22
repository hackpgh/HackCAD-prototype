---
id: R-DRW-010
title: General tolerance block and finish symbols
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 10
source: [F-DRW-4.C1, F-DRW-4.C3, F-DRW-4.AC1, F-DRW-4.AC3]
constrained_by: [A-DRW-1, A-PROF-1, M-DRW-1]
design: [SCR-DRAW-01.E3, SCR-DRAW-01.E4]
requires: [R-DRW-003, R-MACH-006]
hash: b5cba1ab4e65
pins: [specification@0.20.18]
---

C1: A-PROF-1 MUST give the Shop drawing template a general tolerance of ±0.1 mm in millimetre documents and ±0.005 in in inch documents, with ±0.5° for angles.
C2: A-DRW-1 MUST write the general tolerance in the title block, as "Unless stated: ±0.1 mm, angles ±0.5°", and let the member change it for the sheet.
C3: A-DRW-1 MUST NOT write the general tolerance on a dimension that has its own tolerance or fit, nor in place of it.
C4: A-DRW-1 MUST draw the surface finish symbol with its Ra value once on each face marked as machined, in a view where that face is seen edge-on.
C5: A-DRW-1 MUST remove the symbol when the mark is removed, and show the new value when it changes.
V1: The block and the symbols match the template, the sheet's edit and the faces' marks.
