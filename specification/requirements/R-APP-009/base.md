---
id: R-APP-009
title: Project units and how values are shown
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 9
source: [F-APP-1.AC2, F-APP-1.C3, SRC-16#p10, SRC-15#p5]
constrained_by: [A-DOC-1, M-DOC-1, A-UI-1]
design: [UXR-SHELL-005, SCR-SHELL-04.E2]
requires: [R-APP-001]
hash: d7c2342f001e
---

C1: A-DOC-1 MUST store one display unit per document (millimetres, inches as fractions, or inches as decimals) and MUST NOT change any stored length when it changes.
C2: A-DOC-1 MUST format inches as fractions to the nearest 1/32 in lowest terms, such as `1 3/8`, and decimal inches to 3 places.
C3: A-DOC-1 MUST format millimetres to at most 2 places, or 3 in a machining project, without trailing zeros.
C4: A-DOC-1 MUST mark a value as rounded when the shown text is not exact, and MUST NOT write a rounded value back to the document.
C5: A-UI-1 MUST show a length in the other unit system when the pointer rests on it.
C6: A-UI-1 MUST let the member change the display unit from the status bar, as one undoable step.
V1: Switching units back and forth leaves the document text unchanged except for the unit.
<!-- file: TC-1.md -->
---
id: TC-1
title: Formatting
verifies: [C2, C3, C4]
---

GoogleTest, core.

**Given** the lengths 34.925 mm, 18.25625 mm, 25 mm, 12.7 mm and 10.126 mm.
**When** each is formatted as fractions, as decimal inches, in mm, and in mm for machining.
**Then** the fractions are `1 3/8`, `23/32`, `31/32` (rounded), `1/2` and `13/32` (rounded); the decimals are `1.375`, `0.719` (rounded), `0.984` (rounded), `0.500` and `0.399` (rounded); 10.126 mm gives `10.13` (rounded) and `10.126` for machining; 25 mm gives `25`.
<!-- file: TC-2.md -->
---
id: TC-2
title: Switching changes nothing stored
verifies: [C1]
---

GoogleTest, core.

**Given** a project in inch fractions with a length of exactly 25 mm.
**When** the unit is switched to mm, to decimal inches and back to fractions.
**Then** the stored length is bit-identical after each switch, and the final document text equals the first.
<!-- file: TC-3.md -->
---
id: TC-3
title: Status bar and hover
verifies: [C5, C6]
---

Qt Test, shell.

**Given** a woodworking project with the parameter `depth` = 25 mm, showing `31/32`.
**When** the pointer rests on the value, then "Millimetres" is chosen from the units in the status bar, and then Undo is pressed.
**Then** the tooltip reads `25 mm`; the value then reads `25`; and after Undo it reads `31/32` again.
<!-- file: prose.md -->
**Requirement.** Each project shows lengths in millimetres, inch fractions or decimal inches. This is only a way of showing them: changing it never changes a stored length. Fractions are rounded to the nearest 1/32 and reduced (`1 3/8`). Decimal inches have 3 places. Millimetres have at most 2 places, or 3 in machining projects, without trailing zeros (the 2 is assumed). When the shown text is not exact, the value is marked as rounded, and the rounded text is never saved. Resting the pointer on a length shows it in the other system. The unit can be changed from the status bar and undone.

**Rationale.** Woodworkers read fractions, printers read millimetres, and a project often mixes both (AP-3). Rounding on screen must never creep into the part.

**Verification.** GoogleTest on formatting; Qt Test on the status bar and hover.
