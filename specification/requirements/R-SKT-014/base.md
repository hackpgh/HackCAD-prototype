---
id: R-SKT-014
title: Mirrored and patterned shapes follow the original
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 14
source: [F-SKT-2.C2, F-SKT-2.AC4, F-SKT-2.AC7]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E1]
hash: 5c490a43448e
pins: [specification@0.5.0]
---

C1: A-SOLV-1 MUST create a mirror image of the selected items across a picked line, tied to the originals by symmetric constraints.
C2: A-SOLV-1 MUST create a linear pattern from a direction, a count and a spacing, and optionally a second direction with its own count and spacing.
C3: A-SOLV-1 MUST create a circular pattern from a centre, a count and a total angle, spaced evenly, with 360° as the starting value.
C4: A-SOLV-1 MUST count the original in the pattern's count, and accept counts from 1 to 1000.
C5: A-SOLV-1 MUST update every copy when the original changes.
C6: A-SOLV-1 MUST NOT report copies as free when the original is fully defined.
C7: A-UI-1 MUST show the count on the pattern as "× n" and accept a parameter for the count and the spacing.
C8: A-DOC-1 MUST turn a single copy into independent geometry on Break link, and leave the other copies linked.
V1: The original is edited and the copies' coordinates are compared with the exact reflection or step.
<!-- file: TC-1.md -->
---
id: TC-1
title: The second slot
verifies: [C1, C5, C6]
---

Framework: GoogleTest.

**Given** a fully defined 19.05 × 355.6 rectangle centred at x = −190.5, and a construction line at x = 0.

**When** it is mirrored across the line, and then the original's width becomes 20.

**Then** the copy is centred at x = 190.5 and the state is `defined`; afterwards the copy is 20 wide.
<!-- file: TC-2.md -->
---
id: TC-2
title: A grid of holes
verifies: [C2, C4, C5]
---

Framework: GoogleTest.

**Given** a Ø3.4 circle at (0,0).

**When** it is patterned 2 along X and 2 along Y at 31 mm, and then the diameter becomes 4.5.

**Then** there are four circles at (0,0), (31,0), (0,31) and (31,31), and all become Ø4.5.
<!-- file: TC-3.md -->
---
id: TC-3
title: A bolt circle
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** a circle at (20,0).

**When** it is patterned around (0,0) with a count of 6 over 360°, and then over 180°; a count of 0 is tried.

**Then** the copies are 60° apart, and then 36° apart from 0° to 180°; the count of 0 is refused.
<!-- file: TC-4.md -->
---
id: TC-4
title: Count from a parameter
verifies: [C7]
---

Framework: Qt Test.

**Given** the parameter vents = 5 and a slot with a linear pattern.

**When** =vents is typed as the count, and then vents becomes 7.

**Then** the label reads "× 5" and then "× 7", with as many slots.
<!-- file: TC-5.md -->
---
id: TC-5
title: Break one link
verifies: [C8]
---

Framework: GoogleTest.

**Given** the four-hole pattern.

**When** the copy at (31,31) is broken out, and the original's diameter becomes 6.

**Then** three circles are Ø6, and the one at (31,31) keeps its size and is reported as free.
<!-- file: prose.md -->
**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A circular pattern spreads its copies evenly over the given angle, a full circle to start with.

Copies follow the original and are not free on their own: when the original is fully defined, the whole sketch can be. The pattern shows its count as "× 4", and the count and spacing can be parameters. Break link makes one copy independent.

**Rationale.** The router table's second T-track slot (SRC-20 step 6) is a mirror, and the sketch must turn black after it. That only works when copies add no freedom.

**Verification.** The original is edited and the copies' coordinates are compared with the exact reflection or step.

- TC-1 (GoogleTest): The second slot.
- TC-2 (GoogleTest): A grid of holes.
- TC-3 (GoogleTest): A bolt circle.
- TC-4 (Qt Test): Count from a parameter.
- TC-5 (GoogleTest): Break one link.
