---
id: R-PRT-004
title: Filament slot per body and face
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 4
source: [F-PRT-2.C1, F-PRT-2.C2, F-PRT-2.C4, F-PRT-2.AC1, F-PRT-2.AC2, F-PRT-2.AC3, F-PRT-2.AC5]
constrained_by: [A-DOC-1, A-NAME-1, A-UI-1, A-REND-1, M-BODY-1]
design: [SCR-PRINT-01.E3, SCR-PRINT-01.I2, SCR-PRINT-01.I3, SCR-PRINT-01.A1, SCR-PRINT-01.A2]
requires: [R-PRT-001]
hash: 683b899926e9
pins: [specification@0.20.9]
---

C1: A-DOC-1 MUST store one filament slot number on every body; a new body has slot 1.
C2: A-DOC-1 MUST store an optional slot on a face, which overrides its body's slot for that face only.
C3: A-NAME-1 MUST keep a face's slot on the same face after a rebuild; when the face no longer exists, the slot is dropped and the body is listed in the rebuild's notes.
C4: A-DOC-1 MUST keep a slot number that the chosen printer does not have, and report the body as "slot 3 is not on this printer".
C5: A-REND-1 MUST draw each body and face in the colour of its slot on the Print tab.
C6: A-UI-1 MUST assign a slot when a filament is dropped on a body or face, when a swatch in the body's right-click menu is picked, and when a slot number key is pressed with the body selected; each is one undoable step.
C7: A-DOC-1 MUST save and reload body and face slots unchanged.
V1: Slots survive edits, saving and a change of printer, and reach the mesh handed to export.
<!-- file: TC-1.md -->
---
id: TC-1
title: A face keeps its own slot through an edit
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a 40 × 20 × 10 box with the text TOAST raised 0.6 mm, body slot 1, the five letters' top faces slot 3,
**when** the box is widened to 60 and rebuilt, then the text is deleted and rebuilt,
**then** after the first rebuild exactly the letters' top faces have slot 3; after the second no face has a slot and the notes name the body.
<!-- file: TC-2.md -->
---
id: TC-2
title: Fewer slots lose nothing
verifies: [C4, C7]
---

GoogleTest.

**Given** a body in slot 3 on the Bambu P1S + AMS,
**when** the Prusa MK4 is chosen, the document is saved and reopened, and the P1S is chosen again,
**then** the body is reported "slot 3 is not on this printer" while the MK4 is chosen, and has slot 3 without a message at the end.
<!-- file: TC-3.md -->
---
id: TC-3
title: Three ways to colour a body
verifies: [C5, C6]
---

Qt Test.

**Given** slots 1 Silver PLA, 2 White PLA, 3 Black PLA, 4 Natural PETG and three bodies in slot 1,
**when** the test drags White onto the first, picks Black in the second's right-click menu, and presses 4 with the third selected,
**then** the bodies have slots 2, 3 and 4, a pixel at the centre of each has its slot's colour within the shading tolerance of the capture, and three undos restore slot 1.
<!-- file: prose.md -->
**Requirement.** Every body has a filament slot, starting at slot 1. A face can have its own slot, which wins over the body's for that face only. The slot stays on its face when the model is edited; if the face disappears, the slot goes with it and the rebuild says so. Changing to a printer with fewer slots loses nothing: the body is marked "slot 3 is not on this printer". On the Print tab everything is drawn in its slot's colour. Members assign a slot by dragging a filament onto a body or face, picking a swatch in the body's right-click menu, or pressing the slot's number with a body selected. Each way is one step to undo.

**Rationale.** Colour on faces lets embossed text print in black on a silver body without a separate part (SRC-24#p22). Faces need persistent names so that an edit does not recolour the wrong one. Starting at slot 1 is assumed.

**Verification.** GoogleTest for storage and rebuild, Qt Test for the three ways to assign.
