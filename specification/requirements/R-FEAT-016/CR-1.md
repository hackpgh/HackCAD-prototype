---
id: R-FEAT-016.CR-1
target: R-FEAT-016
kind: correction
version: 0.14.3
date: 2026-12-18
issue: "#42"
summary: "as built (#42): insert and slot holes end flat; X and Y are measured from the project's origin as seen on the face; refusals are C9 and TC-7; TC-5 names the M4 head of 7.5 mm; the tests are named"
from: ca01a64ab47f
to: 9e91b50689d0
---

## Clauses

@ C3 edit
~ A-EVAL-1 MUST go Through until it leaves the last material in its path, or to a depth measured to the full diameter, with a 118° drill point below it for drilled [-holes.-]{+holes: all types but Heat-set insert and Slot, which end flat.+}
@ C5 edit
~ A-EVAL-1 MUST place holes{+ on a flat face+} by X and Y [-from-]{+in+} the face's [-origin,-]{+plane, measured from the project's origin as seen on the face with X level,+} on sketch points, or centred on a round edge, and follow when these move.
@ C9 insert after C8
+ A-EVAL-1 MUST refuse a size the library does not have, a Custom size without a diameter, a hole that neither goes Through nor has a depth, and a Modelled thread on anything but a Tapped hole of a library screw.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the bores are Ø3.4, Ø4.2 and the insert's table value; the first removes 90.792 mm³ (± 0.001); the tapped hole has a 118° point below 8 mm; the counterbore takes the head completely.
+
+Test: `hole_test` `sizes_from_the_library`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the cone has the head's diameter at the surface (± 0.01 mm) and the screw's angle of 82°.
+
+Test: `hole_test` `countersink`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the four holes move by 20 mm too and keep their angles.
+
+Test: `hole_test` `positions_follow_a_round_edge`.
--- a/TC-4.md
+++ b/TC-4.md
@@ -13 +13,3 @@
 **Then** it is 3.4 mm wide, its centres are 3 mm apart, and it points at 30° (± 0.01°).
+
+Test: `hole_test` `slot`.
--- a/TC-5.md
+++ b/TC-5.md
@@ -12,2 +12,4 @@
 
-**Then** the bore shows 4.5 and the head size of M4; with Custom the field is free and the bore becomes Ø4.6.
+**Then** the bore shows 4.5 mm and the head 7.5 mm (the M4 socket head of 7 mm and 0.5 mm of room); with Custom the field is free and the bore becomes Ø4.6.
+
+Test: `viewport_hole_test` `sizesComeFromTheLibrary`.
--- a/TC-6.md
+++ b/TC-6.md
@@ -10,4 +10,6 @@
 
-**When** the top is clicked, then a position beside the plate is typed.
+**When** the top is clicked, then a second place is clicked and its X typed so that it lies beside the plate.
 
 **Then** first "Breaks through the other side" in amber and OK is possible; then the ghost is red with "This hole misses the part" and OK is off.
+
+Test: `viewport_hole_test` `breaksThroughOrMisses`, and in the core `hole_test` `breaks_through_or_misses`.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,15 @@
+---
+id: TC-7
+title: What does not go together
+verifies: [C9]
+---
+
+GoogleTest.
+
+**Given** an 80 × 40 × 10 mm block.
+
+**When** holes are asked for with the size M99; with Custom and no diameter; with neither Through nor a depth; and as a Simple hole with a Modelled thread.
+
+**Then** each is refused with its reason: "The library has no size M99.", "A hole of custom size takes a `diameter`.", "A hole goes `through` or to a `depth`." and "Only a tapped hole for a screw of the library can have a modelled thread."
+
+Test: `hole_test` `refuses_what_does_not_go_together`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. With Custom the member types them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter, and a drilled hole ends in a 118° point. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y, on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.
+**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. With Custom the member types them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter, and a drilled hole ends in a 118° point, while the hole for an insert and a slot end flat. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y on a flat face (measured from the project's origin, as seen on that face), on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.
 
```
