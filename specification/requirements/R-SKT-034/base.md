---
id: R-SKT-034
title: "Corner groups: one value for many corners"
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 34
source: [F-SKT-7.C1, F-SKT-7.C2, F-SKT-7.C3, F-SKT-7.C4, F-SKT-7.AC1, F-SKT-7.AC2, F-SKT-7.AC3, F-SKT-7.AC5]
constrained_by: [A-DOC-1, A-SOLV-1]
requires: [R-SKT-012, R-SKT-017, R-PRM-006]
design: [SCR-SKETCH-03.E2, SCR-SKETCH-03.E3, SCR-SKETCH-03.E4, SCR-SKETCH-02.S4]
hash: 4653d0d69693
pins: [specification@0.10.27]
---

C1: A-SOLV-1 MUST store a corner group as one equal constraint over its corners plus one radius or chamfer dimension.
C2: A-SOLV-1 MUST make the corners of a group Round (a tangent arc of the radius), Chamfer (a straight cut that takes the same distance off both sides) or Sharp (no change, the same as 0).
C3: A-SOLV-1 MUST regroup the corners of a four-cornered shape for All the same, Top / bottom, Left / right, Diagonals and Each its own, and offer only All the same and Each its own for other shapes.
C4: A-SOLV-1 MUST give a group that is split off the type and the value expression of the group it came from, so that no corner moves.
C5: A-SOLV-1 MUST give a corner that joins a group that group's type and value.
C6: A-SOLV-1 MUST letter the groups A, B, C and so on, keep a group's letter while it exists, and give a new group the first unused letter.
C7: A-SOLV-1 MUST write a group in the rule list as "Corners A (top) equal · R = r_corner".
C8: A-SOLV-1 MUST leave the shape's other dimensions as they are when a corner changes, measured to the original corner points.
C9: A-DOC-1 MUST record each regrouping, change of type and change of value as one undo step.
V1: The handheld outline of SRC-18 is built step by step, and its radii, letters and overall size are read after each step.
<!-- file: TC-1.md -->
---
id: TC-1
title: The handheld outline
verifies: [C1, C3, C4, C5, C6, C8]
---

Framework: GoogleTest.

**Given** a 240 × 105 rectangle locked to the origin, and the parameters r_corner = 12 and r_grip = 30.

**When** All the same with =r_corner; Top / bottom; group B to =r_grip; the top right corner split off and set to 4; then top right joined to top left again.

**Then** the radii (top left, top right, bottom left, bottom right) are 12,12,12,12; 12,12,12,12; 12,12,30,30; 12,4,30,30; 12,12,30,30. The split corner's letter is C, and the outline is 240 × 105 at every step.
<!-- file: TC-2.md -->
---
id: TC-2
title: The three types
verifies: [C2]
---

Framework: GoogleTest.

**Given** a 40 × 20 rectangle with one group at 5.

**When** the type is Round, then Chamfer, then Sharp.

**Then** the areas are 800 − (4 − π) × 25 = 778.54, then 800 − 50 = 750, then 800 mm², within 0.01.
<!-- file: TC-3.md -->
---
id: TC-3
title: Other shapes
verifies: [C3]
---

Framework: GoogleTest.

**Given** an L-shaped outline with six corners.

**When** the presets are requested, and All the same at 3 is applied.

**Then** the presets are All the same and Each its own, and there are six rounds of 3, the inside corner included.
<!-- file: TC-4.md -->
---
id: TC-4
title: The rule list
verifies: [C7]
---

Framework: Qt Test.

**Given** the handheld outline after the third step.

**When** the rule list is read.

**Then** it has the rows "Corners A (top) equal · R = r_corner" and "Corners B (bottom) equal · R = r_grip", and no separate rows for arcs or tangents.
<!-- file: TC-5.md -->
---
id: TC-5
title: Undo
verifies: [C9]
---

Framework: GoogleTest.

**Given** the handheld outline after Top / bottom, with B set to 30.

**When** undo runs twice.

**Then** B is 12 after the first, and after the second all corners are group A.
<!-- file: prose.md -->
**Requirement.** The corners of a closed shape are held in groups. A group has a letter, a type and one value, and its corners always share them. The type is Round, Chamfer (the same distance off both sides) or Sharp, which is the same as 0. The value can be a number, a parameter or a formula.

For a shape with four corners there are five ways to group: all the same, top and bottom, left and right, diagonals, or each on its own. Other shapes have the first and the last. A new group starts with the value of the group it came from, so nothing moves until a new value is typed. A corner that joins a group takes over its value. Letters stay with their groups.

The shape's width and height do not change when its corners do. In the rule list a group is one line: "Corners A (top) equal · R = r_corner". Each change is one undo step.

**Rationale.** SRC-18 notes that a group is only an equal rule plus one radius, "so the constraint list and solver need nothing new". Starting a new group at the old value lets the member explore groupings without damage.

**Verification.** The handheld outline of SRC-18 is built step by step, and its radii, letters and overall size are read after each step.

- TC-1 (GoogleTest): The handheld outline.
- TC-2 (GoogleTest): The three types.
- TC-3 (GoogleTest): Other shapes.
- TC-4 (Qt Test): The rule list.
- TC-5 (GoogleTest): Undo.
