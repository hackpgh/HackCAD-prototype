---
id: F-SKT-1
title: Sketch on any face or plane
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 1
source: [SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8]
requires: [F-APP-1, F-VIEW-1]
hash: 1a0377113ba5
pins: [definition@0.4.3]
---

G1: A member can start drawing on any flat part of the model without building a plane first, and the drawing stays with that face when the model changes.
C1: Must: start a sketch on any planar face, datum plane or origin plane (SK-1).
C2: Must: accept a face of any body, including a library part and a body other than the active part.
C3: Must: keep the sketch attached to its face, so the sketch follows when the face moves or changes size (SK-1).
C4: Must: keep a sketch whose face has disappeared, flagged, so that it can be attached again.
C5: Should: offer a sketch on a plane through the face when the face is too small or faces the wrong way to sketch on (UF-05).
C6: Must: offer a tangent plane at the picked point, or a projected sketch, when the picked face is curved.
AC1: A sketch started on a planar face has its origin at the face's centroid, and the view turns to look straight at the face (UC-1). (SRC-20#p6, step 4)
AC2: A sketch on the top face of a 20 in board that is then made longer moves with the face, and its shapes keep their distances to the sketch origin (UC-1). (SRC-20#p6, step 4)
AC3: A sketch starts on the end face of a rail and on the top face of a motor, neither of which belongs to the part being designed (UC-1). (SRC-27#p6, step 5; SRC-27#p8, step 7)
AC4: When the face a sketch sits on no longer exists, the sketch and all its geometry are still in the project, marked as needing a new face (UC-1).
AC5: Picking the narrow front strip of a cabinet top offers a sketch on a plane through it, and choosing the Right plane starts the sketch there (UC-2). (SRC-23#p8, step 7)
AC6: Picking a curved face offers a tangent plane at the picked point instead of refusing (UC-2).
N1: The origin planes and datum planes are part of every part; sketching needs no set-up step.
<!-- file: prose.md -->
**Problem.** In most CAD programs a newcomer must create and position a plane before drawing anything, and the drawing is left behind when the model changes.

**Change.** Any flat face can be drawn on: one of your own body, of another body, or of a bought part such as a motor or a rail. So can the Top, Front and Right planes. The sketch's origin is at the centre of the face, the view turns to face it, and the sketch follows the face when an earlier size changes. If the face disappears, the sketch is kept and flagged, never deleted.

When a face is too small to draw on or faces away, HackCAD offers a plane through it instead. A curved face offers a tangent plane at the point you picked, or a projected sketch.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Draw on a face of the model
---

**Actor.** A member with a part, or a bought part, already in the project.

**Precondition.** The project has at least one flat face or plane to draw on.

**Goal.** Draw a shape exactly where it belongs on the model.

**Outcome.** The new sketch sits on the chosen face with its origin at the face's centre. It moves with the face when the model is edited, and it is kept and flagged if the face is ever lost.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Draw where no usable face exists
---

**Actor.** A member who picks a face that is narrow, turned away or curved.

**Precondition.** The picked face cannot carry a useful sketch.

**Goal.** Start the drawing at that place without learning about datum planes.

**Outcome.** The member accepts an offered plane through the face, or a plane tangent to it, and is drawing on it. No separate plane had to be built.
