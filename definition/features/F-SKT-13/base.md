---
id: F-SKT-13
title: Library part shapes in a sketch
status: active
version: 0.12.0
rev: 0
page: FEAT.SKT
slot: features
order: 13
hash: d50199a80814
source: [SRC-44]
requires: [F-SKT-1, F-SKT-3, F-SKT-10, F-LIB-1]
---

G1: A member makes a cutout for a nut, a motor or another library part from the part itself, without looking up or keeping a record of its dimensions.
C1: Must: bring the shape of a library part, at the size and settings the member chooses, into an open sketch (SRC-44).
C2: Must: offer the shape as seen from the top, the front and a side, so that a cutout can be made for a part that lies or stands (SRC-44).
C3: Must: let the member choose between a copy, whose lines belong to the sketch, and a reference, which is only lined up with (SRC-44).
C4: Must: bring a copy in with its own rules and sizes in place, so that it moves and turns as one shape and keeps its size until the member changes it (SRC-44).
C5: Must: let the member place, turn and mirror the shape when it comes in, and turn it later (SRC-44).
C6: Should: offer, besides the outer outline, the edges and holes that are seen inside it (SRC-44).
C7: Must: leave the part itself out of the project's parts, parts list and exports when only its shape is used.
AC1: An M3 hex nut brought into a sketch from the top is a hexagon 5.5 mm across its flats, ready with its rules; it can be moved and turned, and nothing else of it is free (UC-1). (SRC-44)
AC2: The same nut from the side is a rectangle 2.4 mm high, and with it a slot for a nut that stands on edge can be cut (UC-1). (SRC-44)
AC3: A closed outline brought in as a copy is shaded and can be cut or extruded like a drawn one (UC-1). (SRC-44)
AC4: A NEMA 17 motor brought in from its shaft side with its inner edges has its round boss and its four holes at their true places (UC-1). (SRC-44)
AC5: Brought in as a reference, the shape is drawn as references are, makes no region and is in no export, and the sketch's own shapes can be lined up with it (UC-1). (SRC-44)
AC6: After a shape was brought in, the model tree and the parts list have no new part (UC-1).
AC7: One undo takes the whole shape out again (UC-1).
N1: The shape is the part's true size. Room for a loose or tight fit is added by the member, for example with Offset; the footprint of F-LIB-2 already cuts with a fit, where a part is inserted in its place.
N2: This works for every part the library has; electronic modules arrive with their shelf (F-LIB-1.AC6).
<!-- file: prose.md -->
**Problem.** A pocket for a nut or an opening for a motor has to match a part whose dimensions the library already knows. Yet to draw it, a maker has to look the dimensions up again and type them into the sketch, or keep a list of them.

**Change.** With a sketch open, choose a part and its size in the library, choose the side it is seen from, and put its shape into the sketch. As a copy it comes with its rules and sizes, so a hexagon for a nut is a proper hexagon that only has to be put in its place. As a reference it only shows where the part would be. Seen from the side, the same nut gives the slot for one that stands on edge. The part itself is not added to the project.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Make a pocket for a nut
---

**Actor.** A member designing a printed part that holds a bought one.

**Precondition.** A sketch is open, and the library has the part.

**Goal.** Get the outline of the part, at its size and from the right side, into the sketch without knowing its dimensions.

**Outcome.** The sketch holds the outline at its true size, in the place and at the angle the member wants, ready to be cut. The project has no additional part.
