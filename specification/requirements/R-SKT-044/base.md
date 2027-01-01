---
id: R-SKT-044
title: Links cannot loop, and shared sketches are not deleted by accident
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 44
source: [F-SKT-11.C3, F-SKT-11.AC3, F-SKT-11.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-043]
design: [SCR-SKETCH-06.S3, SCR-SKETCH-06.S4]
hash: 5909a7124d8c
pins: [specification@0.21.4]
---

C1: A-EVAL-1 MUST refuse a link whose source depends, through any chain of features, on the part and step where the instance would go.
C2: A-EVAL-1 MUST return the reason as a sentence that names one chain, such as "This would make a loop: Sketch 4 is built from Plate".
C3: A-UI-1 MUST show a sketch that would loop in grey for Linked, with the reason on hover, and keep Copy available.
C4: A-EVAL-1 MUST refuse a history reorder that would make an existing link loop, with the same kind of reason.
C5: A-UI-1 MUST ask before a sketch with linked instances is deleted, naming the number of parts, and offer Unlink all and delete, and Cancel.
C6: A-DOC-1 MUST on Unlink all and delete turn every instance into an independent copy and delete the source, as one undo step.
V1: Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.
<!-- file: TC-1.md -->
---
id: TC-1
title: Direct and through a chain
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** part Plate with Sketch 1 and Extrude 1, Sketch 4 on a face of Extrude 1, and a part Cover whose sketch is projected from Sketch 4.

**When** a step before Extrude 1 in Plate is being edited, and the Sketches panel is opened.

**Then** Sketch 4 and Cover's sketch are grey for Linked, each with a reason that names its chain; Copy is enabled for both.
<!-- file: TC-2.md -->
---
id: TC-2
title: Reordering
verifies: [C4]
---

Framework: GoogleTest.

**Given** a linked instance at step 5 of Plate, whose source is projected from step 3.

**When** the instance is moved before step 3.

**Then** the move is refused with a reason that names step 3, and the order is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: Delete a shared sketch
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the pattern linked into three parts.

**When** the source is deleted and Cancel is chosen; it is deleted again with Unlink all and delete; then undo is pressed once.

**Then** the question reads "3 parts link to this sketch"; after Cancel nothing has changed; after the second all three parts have the same volume as before and no link; after the undo the source and the three links are back.
<!-- file: prose.md -->
**Requirement.** A linked sketch may not depend on the place where it is used. Sketches that would make such a loop are grey for Linked in the Sketches panel, and hovering one says why: "This would make a loop: Sketch 4 is built from Plate". An independent copy is still possible. Moving a step in the history so that a link would loop is refused in the same way.

Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. One undo brings everything back.

**Rationale.** Guard rails from SRC-28. A loop has no right answer, so it is better greyed out beforehand than reported afterwards.

**Verification.** Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.

- TC-1 (Qt Test): Direct and through a chain.
- TC-2 (GoogleTest): Reordering.
- TC-3 (Qt Test): Delete a shared sketch.
