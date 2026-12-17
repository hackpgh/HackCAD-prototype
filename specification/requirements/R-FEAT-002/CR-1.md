---
id: R-FEAT-002.CR-1
target: R-FEAT-002
kind: revision
version: 0.10.35
date: 2026-12-17
issue: "#29"
summary: "as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first"
from: b7163f3a1020
to: ca0ccb172eb4
---

## Clauses

@ C5 edit
~ A-EVAL-1 MUST support New body, Join, Cut and Intersect on [-all-]{+one+} [-bodies-]{+body+} of the [-part that-]{+part:+} the [-shape touches, or on those-]{+one+} the member [-picks.-]{+names, else the body whose face the sketch lies on, else the last body of the part.+}
@ C8 edit
~ A-UI-1 MUST let every [-number-]{+distance and offset+} of the panel be a number with unit, an expression or [-=name.-]{+=name; the taper is a number of degrees.+}
@ C9 insert after C8
+ A-UI-1 MUST read a negative distance on One side as that distance in the other direction.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** One step can extrude several closed regions or flat faces. The distance goes to one side, to both sides equally (the typed value is the total), or to each side separately; or the shape ends at a picked face and follows it. It can start at an offset from the sketch. The sides can lean by −45° to +45° (assumed limits); a positive taper leans them in. The result makes a new body, joins, cuts, or keeps the overlap, on every body it touches unless the member picks some. After a join, faces in one plane become one face. Errors are given when there is nothing to join or cut, when the taper closes the shape before its end ("the sides meet before 26 mm"), and when the end face is not met. Every field takes a number with unit, an expression or a parameter.
+**Requirement.** One step can extrude several closed regions or flat faces. The distance goes to one side, to both sides equally (the typed value is the total), or to each side separately; or the shape ends at a picked face and follows it. It can start at an offset from the sketch. The sides can lean by −45° to +45° (assumed limits); a positive taper leans them in. The result makes a new body, joins, cuts, or keeps the overlap, with one body: the one named, else the body the sketch is drawn on, else the last body of the part (as built, #29; working on every body it touches is left for later). After a join, faces in one plane become one face. Errors are given when there is nothing to join or cut, when the taper closes the shape before its end ("the sides meet before 26 mm"), and when the end face is not met. Every distance takes a number with unit, an expression or a parameter; a minus on One side turns the direction round, so "−3/8 in" on a face cuts into it. The taper is a plain number of degrees.
 
```
