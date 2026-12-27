---
id: R-WOOD-011
title: Test fit
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 11
source: [F-WOOD-8.C1, F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3]
constrained_by: [A-KERN-1, A-WOOD-1, A-UI-1]
design: [SCR-WOOD-04.E1, SCR-WOOD-04.E2, SCR-WOOD-04.S1, SCR-WOOD-04.S2, SCR-WOOD-04.I1, SCR-WOOD-04.I2, SCR-WOOD-03.S3, SCR-WOOD-03.I5]
requires: [R-WOOD-005, R-WOOD-006]
hash: 525d7e50e28f
pins: [specification@0.20.9]
---

C1: A-WOOD-1 MUST report as a gap any distance above 0.010 in between faces that a joint brings together, beyond the joint's own fit gap.
C2: A-WOOD-1 MUST report as an overlap any two bodies that share a volume more than 0.001 in deep.
C3: A-WOOD-1 MUST give for each place its kind, the two parts and the size, sorted from largest to smallest, with sizes in the document's units.
C4: A-WOOD-1 MUST run after each joint is made or changed, and on request, in the background; for 50 parts it MUST finish within 2 s.
C5: A-WOOD-1 MUST repair a gap or overlap in a joint on request by changing the length of the part that enters the joint, as one undoable step, and refuse when that part's length is set by a parameter, naming it.
C6: A-UI-1 MUST outline gaps in amber and overlaps in red with hatching, and zoom to a place when it is clicked.
C7: A-UI-1 MUST show "All joints fit" when nothing is found.
V1: Seeded gaps and overlaps are found with the right size, designed joints give no report, and a repair clears it.
<!-- file: TC-1.md -->
---
id: TC-1
title: Gaps and overlaps
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** three bookshelf copies: as designed with a fit gap of 1/32; with one shelf 1/16 in short at one end; and with a shelf moved 1/8 in into a side below its dado,
**when** each is tested,
**then** the results are none; one gap of 1/16 naming Shelf and Left side; and an overlap 1/8 in deep first in the list.
<!-- file: TC-2.md -->
---
id: TC-2
title: Fix fit
verifies: [C5]
---

GoogleTest.

**Given** the short shelf, once with a typed length and once with the length `shelf_l`,
**when** Fix fit runs,
**then** the first gets 1/16 in longer, reports nothing, and one Undo restores it; the second is refused, naming `shelf_l`.
<!-- file: TC-3.md -->
---
id: TC-3
title: Automatic and fast
verifies: [C4]
---

GoogleTest benchmark.

**Given** a cabinet project with 50 parts and 60 joints,
**when** a joint changes,
**then** a test runs without being asked and finishes within 2 s on the CI reference machine.
<!-- file: TC-4.md -->
---
id: TC-4
title: What the member sees
verifies: [C6, C7]
---

Qt Test.

**Given** the second bookshelf of TC-1,
**when** Test fit opens, its row is clicked, and Fix fit is clicked,
**then** an amber outline is at the joint, the joint fills at least a fifth of the view after the click, and then "All joints fit" is shown.
<!-- file: prose.md -->
**Requirement.** Test fit compares the parts as they stand. A space of more than 0.010 in where a joint should touch is a gap (a fit gap set on purpose does not count). Two bodies that share more than 0.001 in are an overlap. The list gives the two parts and the size, largest first, for example "Gap 1/16 in · Shelf 2 in Left side". Gaps are outlined in amber, overlaps in red and hatched; a click shows the place. It runs by itself after each joint, without holding up the window, and takes at most 2 seconds for 50 parts. Fix fit changes the length of the part that goes into the joint. If that length is set by a parameter, HackCAD names the parameter and leaves the choice to the member. When nothing is found, it says "All joints fit".

**Rationale.** SRC-16#p20 describes the automatic check and Fix fit. The limits are assumed: 0.010 in is about the thickness of two sheets of paper, and less than most saws can hold.

**Verification.** GoogleTest with seeded faults, Qt Test for the list.
