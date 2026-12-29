---
id: R-FEAT-016.CR-2
target: R-FEAT-016
kind: correction
version: pending
date: 2026-12-28
issue: 86
summary: "as built (#86): a screw's sizes can be typed over and are marked, a tapped hole is drilled deeper than its thread, and the tables reach M12 and 1/2 in"
from: 9e91b50689d0
to: 3288339f64b3
---

## Clauses

@ C2 edit
~ A-LIB-1 MUST supply, for each screw and insert size, the clearance, head, tap-drill and insert dimensions with their source; the step MUST store the size's [-ID-]{+ID,+} and [-not-]{+of+} the [-numbers.-]{+numbers only those that the member typed over.+}
@ C3 edit
~ A-EVAL-1 MUST go Through until it leaves the last material in its path, or to a depth measured to the full [-diameter,-]{+diameter (for a tapped hole the depth of the thread, with the drill three pitches deeper),+} with a 118° drill point below it for drilled holes: all types but Heat-set insert and Slot, which end flat.
@ C7 edit
~ A-UI-1 MUST fill in the sizes from the chosen screw or [-insert-]{+insert, mark a screw's size that the member typed over as their own, with a way back to the standard size,+} and [-unlock-]{+keep+} [-them-]{+an+} [-only-]{+insert's+} [-for-]{+sizes+} [-Custom.-]{+locked.+}
@ C8 edit
~ A-UI-1 MUST warn in amber when a blind hole breaks through the other side, {+for a tapped hole also when its drill leaves less than 1 mm, +}and show the hole in red when it misses the part.

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -8,3 +8,3 @@
 
-**Given** a counterbore for M3 with locked sizes.
+**Given** a counterbore for M3.
 
@@ -12,3 +12,3 @@
 
-**Then** the bore shows 4.5 mm and the head 7.5 mm (the M4 socket head of 7 mm and 0.5 mm of room); with Custom the field is free and the bore becomes Ø4.6.
+**Then** the bore shows 4.5 mm and the head 8 mm (the counterbore of IS 3406-2 for an M4 socket head of 7 mm); with Custom the bore becomes Ø4.6.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. With Custom the member types them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter, and a drilled hole ends in a 118° point, while the hole for an insert and a slot end flat. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y on a flat face (measured from the project's origin, as seen on that face), on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.
+**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. A screw's size can be typed over; it is marked as the member's own and can go back to the standard. With Custom the member types all of them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter (a tapped hole's depth is that of its thread, and it is drilled three pitches deeper), and a drilled hole ends in a 118° point, while the hole for an insert and a slot end flat. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y on a flat face (measured from the project's origin, as seen on that face), on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.
 
@@ -4,3 +4,3 @@
 
-The first tables hold M2 to M8, #4 to 1/4 in, #10, M2 to M5 heat-set inserts and the 1/4-20 insert. Clearance holes follow ISO 273 medium and the US normal fit; tap drills are nominal diameter minus pitch. These standards are assumed, because the sources name no table. Full thread standards come with F-MACH-3.
+The tables hold M2 to M12, #4 to 1/2 in in UNC and UNF, M2 to M5 heat-set inserts and the 1/4-20 insert. R-MACH-004 and R-MACH-005 say where the sizes of the screws come from.
 
```
