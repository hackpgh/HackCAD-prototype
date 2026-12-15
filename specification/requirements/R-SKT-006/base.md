---
id: R-SKT-006
title: A sketch follows its face and survives losing it
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 6
source: [F-SKT-1.C3, F-SKT-1.C4, F-SKT-1.AC2, F-SKT-1.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-005]
design: [SCR-SKETCH-01.S7]
hash: b6ed1cdda225
pins: [specification@0.5.0]
---

C1: A-EVAL-1 MUST recompute the sketch plane from its face on every rebuild, before the sketch's own features are built.
C2: A-EVAL-1 MUST keep the geometry's coordinates relative to the sketch plane when the plane moves.
C3: A-DOC-1 MUST keep a sketch whose face can no longer be found, with all its geometry and constraints, at its last known plane and with the status `face lost`.
C4: A-UI-1 MUST show the banner "This sketch lost its face" with the button Pick a new face on a sketch with the status `face lost`.
C5: A-DOC-1 MUST attach a sketch to a newly picked planar face as one undo step, keeping its geometry and constraints.
V1: The face is moved, resized and removed in turn; the sketch moves, moves, and is kept and flagged.
<!-- file: TC-1.md -->
---
id: TC-1
title: The plane follows
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a box 100 × 60 × 10 with a sketch on its top face, holding a circle at sketch position (10, 5).

**When** the box's height becomes 20 and its length 140, with the near corner fixed at the origin.

**Then** the sketch origin is (70, 30, 20), and the circle's centre is still (10, 5) in the sketch and (80, 35, 20) in the project.
<!-- file: TC-2.md -->
---
id: TC-2
title: The face disappears
verifies: [C3]
---

Framework: GoogleTest.

**Given** a sketch with four lines and six constraints on the top of a boss.

**When** the boss's feature is deleted and the model rebuilds.

**Then** the sketch has the status `face lost`, four lines, six constraints and its former plane.
<!-- file: TC-3.md -->
---
id: TC-3
title: Attach again
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** the sketch from the former test, open in sketch mode.

**When** Pick a new face is clicked, and then the box's top face.

**Then** the banner disappears, the sketch lies on the top face with its four lines, and one undo brings the banner back.
<!-- file: prose.md -->
**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin.

If the face no longer exists, the sketch is kept exactly as it was, in its last position, and marked as having lost its face. A banner says so and offers Pick a new face. Choosing one attaches the same drawing there, and one undo takes it back.

**Rationale.** SRC-15 says that a sketch whose face disappears is "flagged, not deleted". Losing a drawing because of an earlier edit is exactly what makes members distrust a history.

**Verification.** The face is moved, resized and removed in turn; the sketch moves, moves, and is kept and flagged.

- TC-1 (GoogleTest): The plane follows.
- TC-2 (GoogleTest): The face disappears.
- TC-3 (Qt Test): Attach again.
