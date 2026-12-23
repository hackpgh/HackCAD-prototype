---
id: R-XCH-004
title: Write 3MF with colours and slots
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 4
source: [F-XCH-2.AC3, F-XCH-2.C1, F-XCH-2.C2, SRC-15#p52, SRC-24#p22]
constrained_by: [A-XCH-1, M-BODY-1, M-PRT-1]
design: [DLG-EXPORT-01.E2, UC-EXPORT-03]
requires: [R-XCH-002]
hash: 019eeaac6a25
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST write valid 3MF in millimetres with one object per body, carrying the body's name.
C2: A-XCH-1 MUST write each body's filament slot and colour, and slot 1 for a body without one.
C3: A-XCH-1 MUST write a face's own slot and colour for the triangles of that face, without making it a separate object.
C4: A-XCH-1 MUST write the slots in the form that the chosen slicer reads, Bambu Studio or PrusaSlicer.
C5: A-XCH-1 MUST write colours in the standard 3MF materials form as well, so that other programs show them.
C6: A-XCH-1 MUST write the project name and the app version into the file's metadata, and no path or member name.
V1: Reading the file back gives the same bodies, slots and colours.
<!-- file: TC-1.md -->
---
id: TC-1
title: Round trip
verifies: [C1, C2, C5, C6]
---

GoogleTest, core, reading with lib3mf.

**Given** the bodies "Shell" (slot 1, silver #C0C0C0), "Wing" (slot 2, white #FFFFFF) and "Pin" (no slot).
**When** they are exported and read back.
**Then** there are three objects with these names in millimetres; slots 1, 2 and 1; the standard colours match; and the metadata holds the project name and version and no folder.
<!-- file: TC-2.md -->
---
id: TC-2
title: A coloured word on a face
verifies: [C3, C4]
---

GoogleTest, core.

**Given** a silver body in slot 1 with the raised word TOAST, whose faces are in slot 3 (black).
**When** it is exported for each slicer and read back.
**Then** there is one object; exactly the triangles of the word's faces carry slot 3 in that slicer's own form; and all others carry slot 1.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: In the real slicers
verifies: [C4]
---

Manual, for each release, with the current Bambu Studio and PrusaSlicer.

**Given** the file from TC-2.
**When** it is opened in the matching slicer and sliced.
**Then** no repair is suggested, the body uses filament 1, the word uses filament 3, and the preview shows both colours.
<!-- file: prose.md -->
**Requirement.** A 3MF file holds one object per body, in millimetres, with its name, filament slot and colour. A body without a slot uses slot 1. A face with its own colour, such as embossed letters, keeps it without becoming a separate object. The slots are written the way the chosen slicer (Bambu Studio or PrusaSlicer) reads them, because the two differ. Colours are also written in the standard form for other programs. The file records the project name and app version, but no path or member name.

**Rationale.** The slot for each body and face is what saves members from colouring the model again in the slicer (EX-3, P3-1).

**Verification.** Reading back with lib3mf, and opening in both slicers.
