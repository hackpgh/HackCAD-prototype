---
id: R-FEAT-003
title: Push or pull a face and record it as a step
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 3
requires: [R-FEAT-002]
source: [F-FEAT-1.AC2, F-FEAT-1.AC8]
constrained_by: [A-EVAL-1, A-KERN-1, A-DOC-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-05.E8, SCR-MODEL-05.I1, SCR-MODEL-05.I4]
hash: 12a9ee3eaec6
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST move one or more picked faces along their outward normal by a signed distance, so that neighbouring faces extend or shrink to meet them.
C2: A-EVAL-1 MUST change the radius by the distance when the picked face is a cylinder.
C3: A-DOC-1 MUST record every push or pull as its own step with its distance, also when it is repeated on the same face.
C4: A-DOC-1 MUST NOT change the sketch or the step that made the face.
C5: A-EVAL-1 MUST return an error when a face would pass the opposite side of the body or vanish.
C6: A-UI-1 MUST start Push-pull with E on a selected face, and make the distance a parameter with Make parameter.
V1: A face is pushed, the original sketch is changed, and both effects are present.
<!-- file: TC-1.md -->
---
id: TC-1
title: Flat and round faces
verifies: [C1, C2]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box with a Ø10 through hole from the top.

**When** the top is pulled by 5 mm; then the hole's face is pushed by 1 mm into the material.

**Then** the height is 25 mm and the hole goes through; the hole is Ø12, and the volume is 30,000 − 2,827.433 = 27,172.567 mm³ (± 0.01).
<!-- file: TC-2.md -->
---
id: TC-2
title: Sloped neighbour
verifies: [C1]
---

GoogleTest.

**Given** the 3° tapered block of R-FEAT-002.TC-2.

**When** its top is pulled by 5 mm.

**Then** the top is 37.380 mm wide (± 0.001) and the sides still lean by 3°.
<!-- file: TC-3.md -->
---
id: TC-3
title: Steps and sketch add up
verifies: [C3, C4]
---

GoogleTest.

**Given** a box from a 40 × 30 mm sketch and a 20 mm extrude.

**When** the right side is pulled by 5 mm, then by 3 mm, and the sketch width is set to 50 mm.

**Then** the history has two push-pull steps; the box is 58 mm wide; the extrude still has 20 mm.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too far
verifies: [C5]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box.

**When** the top is pushed by 20 mm.

**Then** code face_vanishes is returned with the largest distance 20 mm, and the body is unchanged.
<!-- file: TC-5.md -->
---
id: TC-5
title: From the keyboard
verifies: [C6]
---

Qt Test.

**Given** the box, with its top selected.

**When** E is pressed, 5 typed, Enter pressed; the distance is right-clicked and Make parameter chosen with the name lift.

**Then** one step "Push-pull 1 · lift = 5" is in the history, and lift is in the Parameters panel.
<!-- file: prose.md -->
**Requirement.** A face of a body can be pulled out or pushed in directly. Its neighbours follow: a sloped side keeps its slope. A round face changes its radius. Several faces can be moved at once by the same distance. Each action is a step with its own distance, which can become a parameter. The sketch and the step that made the face stay as they are; their later changes and the push add up. A push that goes through the body, or makes the face vanish, is refused.

**Rationale.** Members want to change a size where they see it, without going back to the sketch (SRC-15#p40, SRC-18#p8). Recording it as a step keeps the history honest.

**Verification.** Volumes for flat, sloped and round neighbours.
