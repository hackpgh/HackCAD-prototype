---
id: R-HIST-008
title: Show the history and roll it back
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 8
requires: [R-HIST-002, R-HIST-003]
source: [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-1.AC3, F-HIST-1.AC7]
constrained_by: [A-UI-1, A-DOC-1, A-EVAL-1, M-PART-1, A-SOLV-1]
design: [SCR-MODEL-02.E1, SCR-MODEL-02.E3, SCR-MODEL-02.E5, SCR-MODEL-02.S1, SCR-MODEL-02.S2, SCR-MODEL-02.S8, SCR-MODEL-02.I1, SCR-MODEL-02.I3, SCR-MODEL-02.A1]
hash: d298ae5b8021
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST list the steps of the active part from left to right in build order, each with its tool icon, name and key value.
C2: A-DOC-1 MUST name a new step with its tool name and the next number never used for that tool in the part, and allow any other name.
C3: A-DOC-1 MUST store the position of the rollback bar in the part and change it by a command that can be undone.
C4: A-EVAL-1 MUST evaluate only the steps before the rollback bar, and take them from the cache when they are there.
C5: A-DOC-1 MUST insert a step made while rolled back at the bar, and move the bar behind it.
C6: A-UI-1 MUST roll back to a step on a click, open it for editing on a double-click, and return to the end with Roll to end.
C7: A-UI-1 MUST show a blue dot on a sketch that is not fully defined and on the first step that uses it, as reported by A-SOLV-1.
C8: A-UI-1 MUST offer rollback, editing and suppressing from the keyboard.
V1: A scripted session builds three steps, rolls back, inserts a fourth and returns to the end.
<!-- file: TC-1.md -->
---
id: TC-1
title: Roll back, insert, return
verifies: [C1, C3, C4, C5, C6]
---

Qt Test.

**Given** a part with Sketch 1, Extrude 1 and Pattern 1 (3 copies).

**When** Extrude 1 is clicked, a 2 mm fillet is added on an edge of the extrude, and Roll to end is clicked.

**Then** after the click one body without copies is shown; the bar reads Sketch 1, Extrude 1, Fillet 1, Pattern 1; at the end all three copies are rounded, and undo twice brings back the state before the fillet.
<!-- file: TC-2.md -->
---
id: TC-2
title: Numbers are not reused
verifies: [C2]
---

GoogleTest.

**Given** a part with Fillet 1 and Fillet 2.

**When** Fillet 2 is deleted, a new fillet is made, and it is renamed "Rim".

**Then** the new step was named Fillet 3 before the renaming, and the references of later steps do not change with the name.
<!-- file: TC-3.md -->
---
id: TC-3
title: Blue dot and keyboard
verifies: [C7, C8]
---

Qt Test.

**Given** a rectangle with both sizes but no position, extruded.

**When** the bar gets the focus, Right and Space are pressed; then the sketch is locked to the origin.

**Then** sketch and extrude show the dot at first; Space suppresses Extrude 1; after locking both dots are gone.
<!-- file: prose.md -->
**Requirement.** The History bar lists the steps of the active part in build order with icon, name and key value ("Fillet 2 · r_top = 12"). New steps are numbered per tool, with the next number never used in that part, so "Fillet 2" never means two different steps; the member can rename them. A click rolls the history back to a step, a double-click edits it, and Roll to end returns. The position of the rollback bar belongs to the part, is saved with it, and can be undone. Only the steps before the bar are built, and normally they come from the cache. A step made while rolled back is inserted at the bar, and later steps follow it when the history is rolled forward. A sketch that is not fully defined, and the first step built on it, carry a blue dot; they work normally. With the keyboard, Left and Right move between steps, Enter edits and Space suppresses.

**Rationale.** This is the timeline members know from Fusion (SRC-15#p17, SRC-28#p4). Numbers that are never reused keep error messages unambiguous.

**Verification.** A scripted session in the app and unit tests of the commands.
