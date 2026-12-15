---
id: R-SKT-002
title: The solver reports what is still free
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 2
source: [F-SKT-3.C3, F-SKT-4.C1, F-SKT-4.C2]
constrained_by: [A-SOLV-1]
requires: [R-SKT-001]
hash: 5681f90efba1
---

C1: A-SOLV-1 MUST report the number of remaining degrees of freedom of a solved sketch, counting 2 for a free point, 4 for a line, 3 for a circle, 5 for an arc and 5 for an ellipse before constraints.
C2: A-SOLV-1 MUST report for each entity whether it is free or fully defined.
C3: A-SOLV-1 MUST report for a free entity the independent directions in which it can move, as unit vectors or rotations about a point.
C4: A-SOLV-1 MUST report the state of the sketch as `free`, `defined` or `conflict`.
C5: A-SOLV-1 MUST NOT count reference geometry or construction status as a freedom.
V1: The reported count matches the count worked out by hand for each fixture.
<!-- file: TC-1.md -->
---
id: TC-1
title: Counts for single entities
verifies: [C1]
---

Framework: GoogleTest.

**Given** five sketches, each with a single unconstrained point, line, circle, arc or ellipse.

**When** each is solved.

**Then** the reported counts are 2, 4, 3, 5 and 5, and each state is `free`.
<!-- file: TC-2.md -->
---
id: TC-2
title: A rectangle loses freedom step by step
verifies: [C1, C2, C4]
---

Framework: GoogleTest.

**Given** a rectangle made of four joined lines with two horizontal and two vertical rules.

**When** it is solved, then a width of 50 is added, then a height of 30, then a lock on its lower left corner, solving after each.

**Then** the counts are 4, 3, 2 and 0; the state is `free` three times and then `defined`, with all four lines reported as fully defined.
<!-- file: TC-3.md -->
---
id: TC-3
title: Directions of motion
verifies: [C3]
---

Framework: GoogleTest.

**Given** the rectangle above with its lower left corner locked and its width set to 50, but no height.

**When** the top edge's directions are read.

**Then** exactly one is reported, the unit vector (0, 1) or (0, −1).
<!-- file: TC-4.md -->
---
id: TC-4
title: Projected and construction geometry
verifies: [C5]
---

Framework: GoogleTest.

**Given** a defined sketch.

**When** a projected line is added, and then one of the sketch's lines is turned into a construction line.

**Then** the count stays 0 after both.
<!-- file: prose.md -->
**Requirement.** After each solve the solver reports how much can still move: for the whole sketch as a number, and for each item whether it is free and in which directions. A free point counts 2, a line 4, a circle 3, an arc 5 and an ellipse 5. Each rule takes some away. A sketch is `free`, `defined` (nothing can move) or in `conflict`.

Geometry projected from other parts follows its source, so it is never counted as free. Turning a line into a construction line changes nothing about its freedom.

**Rationale.** The colours, the arrows and the sentence in the status bar all come from this one report, so they cannot contradict each other. Members see words, not this number.

**Verification.** The reported count matches the count worked out by hand for each fixture.

- TC-1 (GoogleTest): Counts for single entities.
- TC-2 (GoogleTest): A rectangle loses freedom step by step.
- TC-3 (GoogleTest): Directions of motion.
- TC-4 (GoogleTest): Projected and construction geometry.
