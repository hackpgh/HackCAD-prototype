---
id: R-FEAT-010
title: Fillet edges in groups
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 10
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-3.AC1, F-FEAT-3.AC2, F-FEAT-3.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, A-NAME-1, A-UI-1, A-PRM-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-06.E1, SCR-MODEL-06.E2, SCR-MODEL-06.E3, SCR-MODEL-06.E4, SCR-MODEL-06.E5, SCR-MODEL-06.E9, SCR-MODEL-06.S1, SCR-MODEL-06.S4, SCR-MODEL-06.I1, SCR-MODEL-06.I2]
hash: 683155a59a42
pins: [specification@0.12.6]
---

C1: A-DOC-1 MUST store in one fillet step any number of groups, each with a letter, a set of edges and one radius.
C2: A-EVAL-1 MUST round all groups of a step together, so that the result does not depend on the order of the groups.
C3: A-DOC-1 MUST let a group take its radius from another group of the step or from a parameter, and refuse a chain of groups that leads back to itself.
C4: A-KERN-1 MUST return the chain of edges that continue a picked edge smoothly (within 0.1°); with Tangent chain on, the step MUST follow that chain after every rebuild.
C5: A-KERN-1 MUST return all inside edges of a body, those whose faces meet at more than 180° measured through the material.
C6: A-DOC-1 MUST keep an edge in one group at most, and the letters of the other groups when a group is removed.
C7: A-UI-1 MUST show the group letter on each picked edge and move an edge to another group when its badge is dragged there.
V1: The case and the ribbed plate of the tutorials are rounded, changed and measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Volume and groups
verifies: [C1, C2]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box.

**When** its four vertical edges are rounded with 3 mm as group A; then the top loop is added as group B with 1 mm; then the same with the letters swapped.

**Then** the first volume is 23,845.487 mm³ (± 0.01) with 10 faces; the two results with both groups have equal volumes.
<!-- file: TC-2.md -->
---
id: TC-2
title: Same as and parameters
verifies: [C3]
---

GoogleTest.

**Given** groups A = r_top (12), B same as A, C = 4.

**When** r_top becomes 10; then A is set to the same as B.

**Then** A and B are 10 and C is 4; the second change is refused, naming A and B.
<!-- file: TC-3.md -->
---
id: TC-3
title: Chain and inside corners
verifies: [C4, C5]
---

GoogleTest.

**Given** a 200 × 190 × 10 mm plate with a 6 mm wide rim and a cross rib, both 12 mm high; and a rounded rectangle block.

**When** Inside corners is used on the plate; one top edge of the block is picked with and without Tangent chain; then one sharp corner of the block's sketch is rounded.

**Then** all rib and rim root edges and inside vertical edges are in group A and no outside edge; the block gives its whole loop, or one edge; after the change the loop includes the new arc.
<!-- file: TC-4.md -->
---
id: TC-4
title: Groups in the panel
verifies: [C6, C7]
---

Qt Test.

**Given** a box with two edges in A and two in B.

**When** the badge of one A edge is dragged onto a B badge; the other A edge is clicked to remove it.

**Then** B has three edges, group A disappears, and B keeps its letter.
<!-- file: prose.md -->
**Requirement.** One fillet step holds groups A, B, C and so on, each with its edges and one radius. All groups are rounded together. A group can be "Same as" another group or use a parameter; a circle of groups is refused. A click on an edge takes all edges that continue it smoothly (within 0.1°; assumed), and this stays true after later changes: if the outline gets another corner, the new edge is rounded too. With Tangent chain off only the clicked edge is taken. "Inside corners" picks every inside edge of the body at once. An edge belongs to one group; its badge can be dragged to another. Removing a group leaves the letters of the others as they are.

**Rationale.** Grouped radii work the same way as in the sketch's Corners panel (SRC-15#p40). Edges are found again by their names (R-HIST-005), which is where fillets break in other tools.

**Verification.** Volumes, counts of rounded edges, and changes of earlier steps.
