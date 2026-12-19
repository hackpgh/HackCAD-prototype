---
id: R-FEAT-005.CR-2
target: R-FEAT-005
kind: correction
version: 0.14.10
date: 2026-12-18
issue: "#254"
summary: "as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar"
from: ef8d0a0ff6cd
to: b335239219e7
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST revolve one or more closed regions of a sketch around a line of that [-sketch or-]{+sketch,+} one of its two axes{+ or an axis of the origin that lies in its plane,+} by more than 0° and up to 360°.
@ C6 insert after C5
+ A-UI-1 MUST offer the X, Y and Z lines of the origin and the sketch's own x and y as axes to click, light the one under the pointer, and say in the hint bar why a click took nothing.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The axes of the origin and of the sketch
+verifies: [C1, C3, C6]
+---
+
+Qt Test and core test.
+
+**Given** a rectangle in a sketch on the Top plane, and another in a sketch 30 mm above it.
+
+**When** R is pressed, the profile clicked, and then empty space, the X or Y line of the origin, the Z line, or the sketch's x or y.
+
+**Then** a click on empty space takes nothing and the hint bar says what can be clicked; the line under the pointer is lit; a click on Y or X takes it and the panel shows "Y" or "X", and Enter adds a ring about it; in the raised sketch "Sketch x" and "Sketch y" are taken, and X and Z are refused with "Z does not lie in the plane of Sketch 1. Click an axis in it". The core turns a region about origin-x, origin-y or origin-z by its volume, and refuses an axis out of the plane.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A closed profile is turned around a line by up to 360°. The line is a line of the profile's sketch, often a construction line, or one of the sketch's two axes, so it always lies in the plane of the profile; a straight edge of a body cannot be picked yet (as built, #30). The profile may touch it, which gives a solid middle, but not cross it. New body, Join, Cut and Intersect work as for Extrude; Intersect with a square blank leaves a turned leg square where the profile is wider than the blank. If the sketch has exactly one construction line, it is taken as the axis.
+**Requirement.** A closed profile is turned around a line by up to 360°. The line is a line of the profile's sketch, often a construction line, one of the sketch's two axes, or the X, Y or Z line of the origin when it lies in the plane of the profile; a straight edge of a body cannot be picked yet (as built, #30). While Revolve is open the origin's three lines are drawn in their colours through the whole model, and the sketch's x and y through its origin; once the profile is picked the one under the pointer lights, and a click takes it (as built, #254). An origin line out of the profile's plane is refused with the reason in the hint bar ("Z does not lie in the plane of Sketch 1. Click an axis in it"), and a click on nothing says what can be clicked. The profile may touch it, which gives a solid middle, but not cross it. New body, Join, Cut and Intersect work as for Extrude; Intersect with a square blank leaves a turned leg square where the profile is wider than the blank. If the sketch has exactly one construction line, it is taken as the axis.
 
```
