---
id: R-SKT-026
title: Project edges and faces into a sketch, linked
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 26
source: [F-SKT-6.C1, F-SKT-6.C2, F-SKT-6.AC1, F-SKT-6.AC2, F-SKT-6.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-KERN-1, A-NAME-1, A-SOLV-1]
requires: [R-SKT-002, R-SKT-005]
design: [SCR-SKETCH-01.E9]
hash: ed731de1cf59
pins: [specification@0.10.1]
---

C1: A-KERN-1 MUST project a picked edge, or every edge of a picked face, at right angles onto the sketch plane, from any body in the project.
C2: A-KERN-1 MUST keep the kind of curve where the projection allows it: a line gives a line, a circle parallel to the plane gives a circle, and a tilted circle gives an ellipse.
C3: A-NAME-1 MUST link each projected entity to its source edge with a persistent reference.
C4: A-EVAL-1 MUST recompute projected geometry on every rebuild in which its source changed, before the sketch is solved.
C5: A-SOLV-1 MUST treat projected geometry as fixed, and accept it in constraints and dimensions.
C6: A-DOC-1 MUST let projected geometry bound regions like drawn geometry, unless it is switched to construction.
C7: A-DOC-1 MUST NOT project the same edge into a sketch twice.
C8: A-EVAL-1 MUST refuse to project an edge that depends on the sketch itself, with the reason "This edge is built from this sketch".
V1: Projected coordinates equal the exact projection before and after the source changes.
<!-- file: TC-1.md -->
---
id: TC-1
title: A motor's boss and holes
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a motor body with a Ø22 boss and four Ø3 holes on a 31 mm square around its axis, and a sketch on its top face.

**When** the boss edge and the four hole edges are projected.

**Then** the sketch has five circles: Ø22 at (0,0), and four of Ø3 at (±15.5, ±15.5), within 1e-6 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Follow a change
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** a sketch on a rail's end face, with the rail's 20 × 40 profile projected and a rectangle 5 mm outside it on each side.

**When** the rail's profile becomes 40 × 40.

**Then** after the rebuild the projected outline is 40 × 40 and the rectangle is 50 × 50.
<!-- file: TC-3.md -->
---
id: TC-3
title: Fixed, and never free
verifies: [C5]
---

Framework: GoogleTest.

**Given** an empty sketch with a projected line.

**When** the freedom is read, and the line is dragged by 10 mm.

**Then** the count is 0 and the line has not moved.
<!-- file: TC-4.md -->
---
id: TC-4
title: A projected hole is a hole
verifies: [C6]
---

Framework: GoogleTest.

**Given** a 60 × 60 rectangle around a projected Ø22 circle.

**When** the regions are computed, then the circle is switched to construction and they are computed again.

**Then** there are two regions, and then one.
<!-- file: TC-5.md -->
---
id: TC-5
title: Twice, and in a circle
verifies: [C7, C8]
---

Framework: GoogleTest.

**Given** a sketch with one projected edge, and a solid extruded from this sketch.

**When** the same edge is projected again; then an edge of the extruded solid is projected.

**Then** the entity count stays the same; the second is refused with "This edge is built from this sketch".
<!-- file: TC-6.md -->
---
id: TC-6
title: A tilted circle
verifies: [C2]
---

Framework: GoogleTest.

**Given** a Ø20 circle on a plane tilted by 60° to the sketch.

**When** it is projected.

**Then** the result is an ellipse with axes 20 and 10.
<!-- file: prose.md -->
**Requirement.** Project copies edges into the sketch from any body in the project: a single edge, or all the edges of a face. They arrive at their true position, seen square to the sketch. Lines stay lines and circles stay circles; a tilted circle becomes an ellipse.

Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.

**Rationale.** SRC-27 sizes an end plate from a rail and a shelf from a motor this way: "the motor's own holes become the shelf's holes, so they line up by design."

**Verification.** Projected coordinates equal the exact projection before and after the source changes.

- TC-1 (GoogleTest): A motor's boss and holes.
- TC-2 (GoogleTest): Follow a change.
- TC-3 (GoogleTest): Fixed, and never free.
- TC-4 (GoogleTest): A projected hole is a hole.
- TC-5 (GoogleTest): Twice, and in a circle.
- TC-6 (GoogleTest): A tilted circle.
