---
id: R-DRW-013
title: Notes on a sheet
status: active
version: 0.21.0
rev: 0
page: REQ.DRW
slot: reqs
order: 13
hash: 90574320033d
source: [SRC-45, F-DRW-1.C8, F-DRW-1.AC9]
constrained_by: [A-DRW-1, A-UI-1, A-DOC-1]
design: [SCR-DRAW-01.E4, SCR-DRAW-01.I13, SCR-DRAW-01.S3]
requires: [R-DRW-004, R-XCH-009]
pins: [specification@0.21.1]
---

C1: A-UI-1 MUST place a note of one or more lines on the paper, or with an arrow to an edge of a view.
C2: A-DRW-1 MUST keep the arrow on its edge when the part changes, and mark the note for review when the edge is gone, as R-DRW-004 does for a dimension.
C3: A-DRW-1 MUST write notes at the size of the sheet's dimension text at every scale, and take a note of up to 1,000 characters.
C4: A-DOC-1 MUST store notes with the sheet, and make adding, changing, moving and removing one an undoable step each.
C5: A-DRW-1 MUST write notes into the exported PDF as text that can be searched; one marked for review MUST be left out and counted with the dimensions left out.
C6: A-UI-1 MUST NOT keep a note without text.
V1: Notes are added, changed, moved and exported, and the part is changed under them.
