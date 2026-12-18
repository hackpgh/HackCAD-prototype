---
id: R-FEAT-035
title: Combine bodies in a part
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 35
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC6, F-FEAT-6.C3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-BODY-1, M-PART-1]
design: [SCR-MODEL-11.E10]
hash: 65b715a9d8b1
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST keep any number of separate bodies in a part, each with a lasting ID, name, material and visibility.
C2: A-EVAL-1 MUST join a body with one or more others, cut them from it, or keep the common volume, as a step.
C3: A-EVAL-1 MUST keep the ID, name and material of the first body for the result, and remove the others unless Keep the other bodies is on.
C4: A-EVAL-1 MUST return an error when bodies to be joined do not touch, or when a cut or intersect leaves nothing.
C5: A-EVAL-1 MUST join bodies that touch on a face, and refuse those that touch only along an edge or in a point.
V1: Volumes of two overlapping blocks are compared for all operations.
<!-- file: TC-1.md -->
---
id: TC-1
title: The operations
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** blocks A and B of 20 × 20 × 20 mm, B moved by 10 mm in X; different materials.

**When** Join, Cut and Intersect are used, and Cut with Keep the other bodies.

**Then** the volumes are 12,000, 4,000 and 4,000 mm³; the result has A's ID, name and material; there is one body, and in the last case two.
<!-- file: TC-2.md -->
---
id: TC-2
title: Camera table on the gear
verifies: [C2]
---

GoogleTest.

**Given** a gear body and a Ø60 table that touches its top face.

**When** they are joined.

**Then** the part has one body with the sum of both volumes.
<!-- file: TC-3.md -->
---
id: TC-3
title: Refused
verifies: [C4, C5]
---

GoogleTest.

**Given** block pairs that are 1 mm apart, that share only an edge, and two equal blocks.

**When** the first two are joined and the third is cut.

**Then** the codes are bodies_do_not_touch, touches_on_edge_only and nothing_left.
<!-- file: prose.md -->
**Requirement.** A part can hold several bodies, each with its own name, material and visibility. Combine joins a body with others, cuts them from it, or keeps only what they share. The first body lends its name and material to the result. The others disappear unless "Keep the other bodies" is on, which is useful for cutting a part with a copy of its neighbour. Bodies that do not touch cannot be joined, and neither can those that touch only along an edge or in a point, because the result could not be printed or cut. A combination that leaves nothing is refused.

**Rationale.** Tools such as a gear generator make bodies that then belong to a larger part (SRC-27#p17).

**Verification.** Volumes and body counts.
