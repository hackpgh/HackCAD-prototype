---
id: R-SKT-056.CR-1
target: R-SKT-056
kind: correction
version: 0.20.4
date: 2026-12-21
issue: "#300"
summary: "as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from"
from: 89d7fdc4a232
to: b788d2631ad2
---

## Clauses

@ C3 edit
~ A-UI-1 MUST set the origin on Set origin here in the right-click menu of a point of the sketch (the point), of the origin mark or of an empty place (the nearest grid crossing), and on Set origin… (DLG-SKETCH-06), which takes the x and y of the origin in the sketch's own axes and the project's units, and refuse a value that is not a number, a parameter or a formula with its reason under the [-field.-]{+field; a formula MUST be worked out once, when it is entered, and not kept.+}
@ C6 edit
~ A-SOLV-1 MUST count from the origin of the sketch at the time of making, and keep it for the rule's life, each rule or dimension made to the origin, so that the rules a sketch already holds, such as Lock position, keep their point when the origin is [-set.-]{+set; the words of such a rule MUST say from the origin while the two are the same, and else from the plane's 0,0 or from where the origin was.+}
@ C7 edit
~ A-REND-1 MUST draw the origin mark of SCR-SKETCH-01.E18 at the origin, with the letter O [-beside-]{+at+} [-it-]{+its lower right+} when it is local and a smaller cross at the plane's own 0,0 then, and draw the {+grid and the +}axes of R-SKT-054 C1 through [-it.-]{+it, while the lines of the project's origin that lie in the plane stay where they are.+}
@ C8 edit
~ A-UI-1 MUST count from the origin, in the sketch, the coordinates of R-SKT-055 and the dimensions made to the origin,{+ for which Dimension takes the origin mark as a point,+} and keep the placement of the sketch in the model, the Sketch x and Sketch y axes of Revolve and the arrows of R-SKT-047 C4 at the plane's own 0,0.
@ C9 insert after C8
+ A-UI-1 MUST disable Set origin here with its reason where the origin is already and while the plane is seen from the side, show neither entry on a line or a curve, disable Reset in DLG-SKETCH-06 while no origin is set, and close that dialog without a change on Esc, on a click elsewhere and when the origin or the sketch changes.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Setting and resetting by each route
-verifies: [C3, C4, C7]
+verifies: [C3, C4, C7, C9]
 ---
@@ -12,2 +12,2 @@
 
-**Then** each takes effect at once with the mark and the letter O there and a smaller cross at the plane's 0,0, the empty place takes the nearest grid crossing, abc is refused with a reason under the field and the origin does not change, the formula is taken, and both resets bring back the plane's 0,0 and the plain mark.
+**Then** each takes effect at once with the mark and the letter O there and a smaller cross at the plane's 0,0, the empty place takes the nearest grid crossing, abc is refused with a reason under the field and the origin does not change, the formula is taken, and both resets bring back the plane's 0,0 and the plain mark; Set origin here is disabled with a reason on the origin itself and from the side, a line has no entry for the origin, and Esc and a click elsewhere leave the origin as it was.
```
