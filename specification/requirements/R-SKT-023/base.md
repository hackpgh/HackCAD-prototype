---
id: R-SKT-023
title: A clash is explained before anything changes
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 23
source: [F-SKT-5.C1, F-SKT-5.C3, F-SKT-5.AC1]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-001, R-SKT-017]
design: [DLG-SKETCH-03.E1, DLG-SKETCH-03.E2, DLG-SKETCH-03.S1, SCR-SKETCH-01.S4]
hash: 47b723c80854
pins: [specification@0.10.1]
---

C1: A-SOLV-1 MUST detect, before applying a new or changed constraint, that it cannot hold together with the existing ones.
C2: A-SOLV-1 MUST return a smallest set of existing constraints that clash with the new one, so that removing any one of the set settles the clash.
C3: A-SOLV-1 MUST describe the clash in one sentence that gives both values: "Width is 50, but the two halves are 30 + 30 = 60" when the set is a chain of lengths, and otherwise "‹new rule›, but ‹existing rules joined with "and"›".
C4: A-DOC-1 MUST keep the sketch's geometry and constraints unchanged, and hold the new constraint as pending, until a choice is made.
C5: A-UI-1 MUST mark the items involved in red and open the conflict card beside them.
C6: A-UI-1 MUST leave the view free to turn and zoom while the card is open, and treat Esc as Keep old.
C7: A-DOC-1 MUST save a sketch with a pending constraint without that constraint.
V1: The document's hash is the same before the clash and while the card is open.
<!-- file: TC-1.md -->
---
id: TC-1
title: The two halves
verifies: [C1, C2, C3, C4]
---

Framework: GoogleTest.

**Given** a rectangle split by a construction line, with halves dimensioned 30 and 30, and ten unrelated rules.

**When** a width of 50 is added.

**Then** the result is `conflict`, the set is exactly the two half dimensions, the sentence is "Width is 50, but the two halves are 30 + 30 = 60", and the document hash is unchanged.
<!-- file: TC-2.md -->
---
id: TC-2
title: A clash of directions
verifies: [C2, C3]
---

Framework: GoogleTest.

**Given** Line 2 is horizontal, and Line 1 is perpendicular to it.

**When** a horizontal rule is added to Line 1.

**Then** the set holds the two existing rules, and the sentence is "Line 1 is horizontal, but Line 1 is perpendicular to Line 2 and Line 2 is horizontal".
<!-- file: TC-3.md -->
---
id: TC-3
title: The card opens and Esc keeps the old
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the two halves in an open sketch.

**When** 50 is typed for the width; the view is zoomed; Esc is pressed.

**Then** three dimensions have the conflict style, the card is within 200 pixels of them and stays through the zoom; after Esc the card is closed and the width is not dimensioned.
<!-- file: TC-4.md -->
---
id: TC-4
title: Saving with the card open
verifies: [C7]
---

Framework: GoogleTest.

**Given** a sketch with a pending constraint.

**When** the document is saved and reopened.

**Then** the sketch opens with its former constraints and no pending one.
<!-- file: prose.md -->
**Requirement.** When a new size or rule cannot hold together with the ones already there, HackCAD finds the smallest group that disagrees and says so in one sentence with both values: "Width is 50, but the two halves are 30 + 30 = 60". For rules without a chain of lengths it reads, for example, "Line 1 is horizontal, but Line 1 is perpendicular to Line 2 and Line 2 is horizontal".

Nothing in the sketch has changed at this point. The items are marked red, a card opens beside them, and the new rule waits. The view can still be turned and zoomed. Esc is the same as keeping the old value, and saving the project leaves the waiting rule out.

**Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing.

**Verification.** The document's hash is the same before the clash and while the card is open.

- TC-1 (GoogleTest): The two halves.
- TC-2 (GoogleTest): A clash of directions.
- TC-3 (Qt Test): The card opens and Esc keeps the old.
- TC-4 (GoogleTest): Saving with the card open.
