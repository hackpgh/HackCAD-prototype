---
id: R-FEAT-007
title: Blend two or more profiles with a loft
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 7
requires: [R-FEAT-002]
source: [F-FEAT-1.AC7, F-FEAT-1.AC8]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-13.E1, SCR-MODEL-13.E8, SCR-MODEL-13.S4, SCR-MODEL-13.A1]
hash: 79a8b79b3c8f
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST loft two or more closed profiles, in the order given, into one closed solid that contains each profile exactly.
C2: A-EVAL-1 MUST match the start points of the profiles so that the sum of the distances between matching points is smallest, and let the member move each match.
C3: A-EVAL-1 MUST follow guide curves that touch every profile.
C4: A-EVAL-1 MUST return an error when two neighbouring profiles lie in one plane, when a guide misses a profile, and when the result crosses itself.
C5: A-UI-1 MUST list the profiles in order and let the member reorder them without the pointer.
C6: A-EVAL-1 MUST support the four operations with the rules of R-FEAT-002.
V1: A round-to-square adapter is measured at its ends and checked for being closed.
<!-- file: TC-1.md -->
---
id: TC-1
title: Round to square
verifies: [C1, C2]
---

GoogleTest.

**Given** a 20 × 20 mm square at Z 0 and a Ø20 circle at Z 30, both centred.

**When** they are lofted.

**Then** the solid is closed; its end faces have 400 and 314.159 mm² (± 0.01); its volume lies between 9,424.8 and 12,000 mm³; no side turns by more than 1° against the straight connection.
<!-- file: TC-2.md -->
---
id: TC-2
title: Guides and errors
verifies: [C3, C4]
---

GoogleTest.

**Given** the same profiles with a guide arc that bulges 5 mm; a guide that ends 1 mm beside the circle; two profiles in one plane.

**When** they are lofted.

**Then** the first has its widest section at the bulge; the others give guide_misses_profile and same_plane.
<!-- file: TC-3.md -->
---
id: TC-3
title: Order and operation
verifies: [C5, C6]
---

Qt Test.

**Given** three profiles picked in the order Z 0, Z 60, Z 30, and a block that the shape touches.

**When** the third is moved up in the list with Alt+Up, Join is chosen and Enter pressed.

**Then** the ghost no longer folds back, and the result is one body with the block.
<!-- file: prose.md -->
**Requirement.** A loft blends two or more closed profiles on different planes into one solid, in the order of the list. Each profile appears exactly in the result. HackCAD chooses matching points so that the shape does not twist; the member can drag them. Optional guide curves shape the sides and must touch every profile. Two neighbouring profiles in one plane, a guide that misses, or a shape that crosses itself are refused. The list can be reordered from the keyboard. New body, Join, Cut and Intersect work as for Extrude.

**Rationale.** Adapters and ergonomic shapes need it (SRC-18#p23).

**Verification.** End faces, closedness and volume limits.
