---
id: R-SKT-037
title: Pick a part's named features to project
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 37
source: [F-SKT-6.C3, F-SKT-6.AC3]
constrained_by: [A-DOC-1, A-LIB-1, A-UI-1]
requires: [R-SKT-026]
design: [DLG-SKETCH-04]
hash: 86438a305f59
pins: [specification@0.10.28]
---

C1: A-LIB-1 MUST list the named features of an inserted library part, as its template defines them.
C2: A-DOC-1 MUST list, for a part made in the project, its hole, slot and pattern features and the features the member has named.
C3: A-UI-1 MUST show the list under Project ▸ From part, with a tick for each feature that is already in the sketch.
C4: A-UI-1 MUST highlight a feature on the part while its row is hovered, also when other geometry hides it.
C5: A-DOC-1 MUST project all edges of a ticked feature that can be seen square to the sketch plane, as one undo step, and remove them when it is unticked.
C6: A-UI-1 MUST show "This part has no named features · Click its edges or faces instead" for an empty list.
C7: A-UI-1 MUST show a search field when the list has more than 10 rows.
V1: A rail, a beam and a nut are picked by name, and the projected positions are compared with the parts.
<!-- file: TC-1.md -->
---
id: TC-1
title: Rail, beam and nut
verifies: [C1, C3, C5]
---

Framework: Qt Test.

**Given** a sketch on the outer face of a 40 × 80 C-beam rail, an X beam and a lead screw nut, each with named features.

**When** the rail's two outer V-slots, the beam's end holes and the nut's mounting holes are ticked.

**Then** the sketch holds the slot lines and the holes at the positions of the parts within 1e-6 mm, the rows are ticked, and each tick was one undo step.
<!-- file: TC-2.md -->
---
id: TC-2
title: A part made here
verifies: [C2]
---

Framework: GoogleTest.

**Given** a part with the features Extrude 1, Hole 1 (four M5), Slot 1 and a fillet the member has named "Grip edge".

**When** its named features are listed.

**Then** the list is "Hole 1 (4)", "Slot 1", "Grip edge".
<!-- file: TC-3.md -->
---
id: TC-3
title: Untick
verifies: [C5]
---

Framework: GoogleTest.

**Given** a sketch with the beam's four end holes projected by name.

**When** the row is unticked.

**Then** the four circles are gone, and other projected edges remain.
<!-- file: TC-4.md -->
---
id: TC-4
title: Hover, search and nothing to show
verifies: [C4, C6, C7]
---

Framework: Qt Test.

**Given** a part with 12 named features behind another part, and a plain box with none.

**When** the list opens for the first, "slot" is typed and the one result is hovered; then it opens for the second.

**Then** one row remains and its feature is drawn highlighted in front of the hiding part; the second list reads "This part has no named features · Click its edges or faces instead".
<!-- file: prose.md -->
**Requirement.** Project ▸ From part lists the named features of a part, so that the right slot or hole can be chosen by name. For a library part the names come from the library, such as "Outer V-slot, left" or "Mounting holes". For a part made in the project, they are its holes, slots and patterns and anything the member has named.

Hovering a name lights up the feature on the part, even behind other parts. Ticking it copies its edges into the sketch, linked as with Project; unticking takes them out again. A search field appears for more than 10 features (an assumed limit). A part without named features says so and suggests clicking its edges.

**Rationale.** UF-42 came from SRC-22 step 4, where the rail's V-slots and the nut's holes sit deep inside an assembly and are hard to click.

**Verification.** A rail, a beam and a nut are picked by name, and the projected positions are compared with the parts.

- TC-1 (Qt Test): Rail, beam and nut.
- TC-2 (GoogleTest): A part made here.
- TC-3 (GoogleTest): Untick.
- TC-4 (Qt Test): Hover, search and nothing to show.
