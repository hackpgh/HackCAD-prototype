---
id: R-SKT-027
title: Projected geometry outlives its source
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 27
source: [F-SKT-6.C4]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-026]
design: [SCR-SKETCH-01.S6]
hash: 0583f088ceb6
pins: [specification@0.10.1]
---

C1: A-DOC-1 MUST keep projected geometry whose source edge can no longer be found, at its last position and with the status `source lost`.
C2: A-UI-1 MUST draw it in grey dashes with a broken-link mark, and show "1 projected edge lost its source", or the number of edges, in the hint bar when the sketch is open.
C3: A-UI-1 MUST offer Pick a new source and Break link on such an edge.
C4: A-DOC-1 MUST keep the constraints and dimensions on the edge after Pick a new source when the new edge is of the same kind, and after Break link in every case.
C5: A-DOC-1 MUST turn the edge into ordinary geometry on Break link, and lock it in place.
V1: The source is deleted, and each of the two repairs leaves the sketch `defined`.
<!-- file: TC-1.md -->
---
id: TC-1
title: The motor is deleted
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a defined sketch with four circles projected from a motor, and an outline dimensioned from them.

**When** the motor is deleted and the sketch is opened.

**Then** the circles are in place with the style `source lost`, the state is `defined`, and the hint bar reads "4 projected edges lost their source".
<!-- file: TC-2.md -->
---
id: TC-2
title: Pick a new source
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** a lost circle of Ø22 with a concentric rule and a distance of 30 to an edge, and another body with a Ø24 boss.

**When** the new boss's edge is picked as the source.

**Then** the circle is Ø24 at the new boss, and the concentric rule and the distance of 30 hold.
<!-- file: TC-3.md -->
---
id: TC-3
title: Break the link
verifies: [C3, C4, C5]
---

Framework: GoogleTest.

**Given** the same lost circle.

**When** Break link is chosen.

**Then** the circle is ordinary and locked, its two rules remain, and the state is `defined`.
<!-- file: prose.md -->
**Requirement.** If the part or edge behind a projected line disappears, the line stays where it was. It is drawn in grey dashes with a broken-link mark, and the hint bar says "1 projected edge lost its source". Everything measured from it still holds.

There are two repairs. Pick a new source links it to another edge, and keeps the rules on it when the new edge is of the same kind. Break link makes it an ordinary line, locked where it is.

**Rationale.** Swapping a motor for another model must not tear a sketch apart. Keeping the last position gives the member something to repair.

**Verification.** The source is deleted, and each of the two repairs leaves the sketch `defined`.

- TC-1 (Qt Test): The motor is deleted.
- TC-2 (GoogleTest): Pick a new source.
- TC-3 (GoogleTest): Break the link.
