---
id: R-PRT-004
title: Filament slot per body and face
status: active
version: pending
rev: 1
page: REQ.PRT
slot: reqs
order: 4
source: [F-PRT-2.C1, F-PRT-2.C2, F-PRT-2.C4, F-PRT-2.AC1, F-PRT-2.AC2, F-PRT-2.AC3, F-PRT-2.AC5]
constrained_by: [A-DOC-1, A-NAME-1, A-UI-1, A-REND-1, M-BODY-1]
design: [SCR-PRINT-01.E3, SCR-PRINT-01.I2, SCR-PRINT-01.I3, SCR-PRINT-01.A1, SCR-PRINT-01.A2]
requires: [R-PRT-001]
hash: 051d4f4acb3d
pins: [specification@0.20.9]
refs: [A-DOC-1, A-NAME-1, A-REND-1, A-UI-1]
---

C1: A-DOC-1 MUST store one filament slot number on every body; a new body has slot 1.
C2: A-DOC-1 MUST store an optional slot on a face, which overrides its body's slot for that face only.
C3: A-NAME-1 MUST keep a face's slot on the same face after a rebuild; when the face no longer exists, the slot is no longer drawn and
  the body is named in the notes of the Print tab.
C4: A-DOC-1 MUST keep a slot number that the chosen printer does not have, and report the body as "slot 3 is not on this printer".
C5: A-REND-1 MUST draw each body and face in the colour of its slot on the Print tab.
C6: A-UI-1 MUST assign a slot when a filament is dropped on a body, or with Shift held on a face, when a slot in the body's right-click menu
  is picked, and when a slot number key is pressed with the body selected in the Bodies list; each is one undoable step.
C7: A-DOC-1 MUST save and reload body and face slots unchanged.
V1: Slots survive edits, saving and a change of printer, and reach the mesh handed to export.
