---
id: R-SKT-049.CR-1
target: R-SKT-049
kind: correction
version: 0.14.7
date: 2026-12-18
issue: "#239"
summary: "as built (#239): a radius and a diameter of one circle are one kind and a reference that is there counts too, its click saying it is measured; the two-item hint; R-SKT-023 TC-3 adds the clashing width as a rule, since the Dimension tool places a width the halves decide as a reference"
from: 0e67b2d893fc
to: 593a8057c61a
---

## Clauses

@ C1 edit
~ A-UI-1 MUST, when the items picked with the Dimension tool already have a dimension of the kind the mouse position chooses (the same length, horizontal or vertical extent, distance, [-diameter,-]{+diameter+} [-radius,-]{+or radius of the same circle or arc,+} or angle between the same two lines),{+ driving or reference,+} show no ghost, light that dimension's label, and say in the hint bar "‹item› already has a size, ‹value›. Click to change {+it", or for two items "‹item› and ‹item› already have a size, ‹value›. Click to change +}it".
@ C2 edit
~ A-UI-1 MUST open the value field on the existing dimension on the click of C1, {+or say "This size is measured, so it can't be typed" when it is a reference (R-SKT-031 C4), +}and add no dimension.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,4 @@
 
+**As built (#239).** The first click on a shape picks it as before; the state of C1 or C5 shows while the mouse chooses the kind, and the click that would place the size does what C2 or C6 says. A radius and a diameter of the same circle count as one kind, so a circle with a radius is not given a diameter beside it; a size that is there as a reference counts too, and its click says that it is measured. C3 counts the sketch's degrees of freedom with and without the candidate (the rank of the solver's equations, `sketch::freedoms`): a candidate that takes none away is already decided. On a sketch of 200 entities the answer takes about 25 ms in an optimised build.
+
 **Verification.** For a line with a length, a rectangle with its width on the top edge, a circle with a diameter and two lines with an angle, each second pick is read for its ghost, hint and what the click adds; the conflict card never opens.
```
