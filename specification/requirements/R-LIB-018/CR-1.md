---
id: R-LIB-018.CR-1
target: R-LIB-018
kind: correction
version: pending
date: 2026-12-25
issue: "#339"
summary: "as built (#339): a part may say that its top is below, no rule holds the shape to the axes, circles about one centre have two free motions, the middle of the extent from the front and the side"
from: 6aa1e7620241
to: 75085648fd0b
---

## Clauses

@ C1 edit
~ A-KERN-1 MUST give the shape of a library part, built at a chosen size and with chosen settings, as seen square from the top, the front and the side of the part's own frame (against its z axis, along its y axis and against its x [-axis).-]{+axis); a part whose file says that its top is below MUST be seen for its top along its z axis.+}
@ C2 edit
~ A-KERN-1 MUST give as the shape the outer outline of the part, and on request also the edges inside it that are seen from that side, without the hidden [-ones-]{+ones, without those between faces that join smoothly,+} and without any line twice.
@ C4 edit
~ A-LIB-1 MUST bring a closed chain of a sketch of the part that gives the outline, or a part of it, in with the entities, the rules and the sizes it has there, a polygon as a polygon of R-SKT-052, [-at-]{+with+} the [-values-]{+sizes+} [-of-]{+as numbers at+} the chosen [-size.-]{+size and without the rules that hold the sketch to its axes, to its origin or in place.+}
@ C5 edit
~ A-SOLV-1 MUST give the lines, arcs and circles that C4 does not cover rules and sizes of their own: ends that meet, tangents, [-horizontal,-]{+on+} [-vertical,-]{+one line, parallel, square to each other,+} equal and concentric where they hold, and sizes {+and angles +}for the [-rest.-]{+rest; no rule MUST hold a line to the axes, as the shape can be turned.+}
@ C6 edit
~ A-SOLV-1 MUST leave a shape with exactly three free motions, its place in two directions and its angle, and no rule that repeats another, whichever of C4 and C5 made [-it.-]{+it; circles about one centre alone have only the two of place, as turning them changes nothing.+}
@ C8 edit
~ A-LIB-1 MUST place the shape with the axis {+of the part, seen from the top, +}or the middle of {+its extent, seen from +}the [-part-]{+front or the side,+} at 0,0, as a point of the shape that rules can use.
@ C9 edit
~ A-LIB-1 MUST give a reason in place of a shape for a side from which the part has no closed [-outline.-]{+outline, or only one narrower or lower than 0.01 mm, and for an outline that no rules hold.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** without inner edges it has the outer outline only; with them also the Ø22 mm boss and four holes on a 31 mm square, each once and no hidden edge; both have three degrees of freedom; the part without an outline gives a reason.
+**Then** without inner edges it has the outer outline only; with them also the Ø22 mm boss, the Ø5 mm shaft and four holes on a 31 mm square, each once and no hidden edge; both have three degrees of freedom; the part without an outline gives a reason.
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** each side gives a shape whose extent equals that of the body from there within 0.01 mm and which has three degrees of freedom, or a reason; a shape held together as one says so.
+**Then** each side gives a shape whose extent equals that of the body from there within 0.01 mm and which has three degrees of freedom, or two when it is only circles about one centre, or a reason; a shape held together as one says so.
```
