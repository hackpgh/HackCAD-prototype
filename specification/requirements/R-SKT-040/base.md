---
id: R-SKT-040
title: "Add to this sketch, or show as reference: always asked"
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 40
source: [F-SKT-10.C3, F-SKT-10.AC3]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-038]
design: [SCR-SKETCH-06.E4, DLG-SKETCH-05, FL-SKETCH-03, UXR-SKETCH-003.C3]
hash: e35088de5039
pins: [specification@0.20.18]
---

C1: A-UI-1 MUST offer Add to this sketch and Show as reference on a selected card while a sketch is open.
C2: A-UI-1 MUST open a chooser with the same two choices when a card is dropped on the canvas of an open sketch, with neither preselected.
C3: A-UI-1 MUST preview the hovered choice in place: in the sketch's own line style for the first, and in violet dashes for the second.
C4: A-DOC-1 MUST change nothing until a choice is made, and nothing on Esc or a click elsewhere.
C5: A-DOC-1 MUST on Add to this sketch copy the source's geometry, constraints and dimensions into the open sketch as ordinary geometry, as one undo step.
C6: A-UI-1 MUST NOT offer the open sketch itself.
V1: Each route leads to the question, and the document is unchanged until it is answered.
<!-- file: TC-1.md -->
---
id: TC-1
title: Drop and choose
verifies: [C2, C3, C4, C5]
---

Framework: Qt Test.

**Given** an open sketch with 4 entities, and a sketch card "Case openings" with 6.

**When** the card is dropped on the canvas; each choice is hovered; Add to this sketch is clicked; undo is pressed.

**Then** no choice has the default state; the previews have the styles `sketch` and `reference`; the sketch has 4 entities until the click, then 10, and 4 after the undo.
<!-- file: TC-2.md -->
---
id: TC-2
title: Leave without choosing
verifies: [C4]
---

Framework: Qt Test.

**Given** the chooser open.

**When** Esc is pressed; it is opened again and the canvas is clicked elsewhere.

**Then** the document's hash is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: From the card
verifies: [C1, C6]
---

Framework: Qt Test.

**Given** an open sketch "Board outline".

**When** the cards of "Case openings" and "Board outline" are selected in turn.

**Then** the first shows both choices, and the second shows neither.
<!-- file: prose.md -->
**Requirement.** When a sketch is brought into the one being edited, HackCAD always asks what is meant. This is so for the buttons on the card and for dragging the card onto the canvas.

- **Add to this sketch** copies the lines, with their rules and sizes. They become ordinary lines to edit.
- **Show as reference** shows them in violet dashes. They are there to line up with and never become part of the sketch.

Hovering a choice previews it in place. Neither is marked as the usual one. Esc, or a click elsewhere, adds nothing.

**Rationale.** UF-108 is a Must. A wrong guess in either direction is expensive: lines that turn up in the cut, or a copy that does not follow.

**Verification.** Each route leads to the question, and the document is unchanged until it is answered.

- TC-1 (Qt Test): Drop and choose.
- TC-2 (Qt Test): Leave without choosing.
- TC-3 (Qt Test): From the card.
