---
id: R-SKT-058.CR-1
target: R-SKT-058
kind: correction
version: pending
date: 2026-12-25
issue: "#338"
summary: "as built (#338): the line that names a rule uses the words of the list, an angle outside 0° to less than 360° is refused, Enter holds the angle that is shown"
from: 432b0964c968
to: 16aa817e71d0
---

## Clauses

@ meta.design
- [SCR-SKETCH-02.E8, SCR-SKETCH-02.S8, SCR-SKETCH-02.I7]
+ [SCR-SKETCH-02.E8, SCR-SKETCH-02.S8, SCR-SKETCH-02.S9, SCR-SKETCH-02.I7]
@ C5 edit
~ A-UI-1 MUST show the angle in grey, disable the field and "Turn", and name the rule under them, {+in the words the list of rules has for it, +}such as "Held by: [-Bottom-]{+Line+} [-edge-]{+1+} is horizontal", while a rule other than that of C3 sets the direction of the polygon.
@ C6 edit
~ A-DOC-1 MUST refuse an angle{+ below 0° or from 360° on, and one+} that the other rules of the sketch do not allow, with the reason under the field, and change nothing.
@ C9 insert after C8
+ A-UI-1 MUST hold the angle shown in "Angle" as C3 does on Enter, also when it was not changed, and leave a free angle free when the field is left unchanged.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** for the first, Angle is grey, Turn is off and the line reads "Held by: Bottom edge is horizontal" with the words the rule has in the list; without the rule both are available; the second is refused with the reason under the field, and the sketch is unchanged.
+**Then** for the first, Angle is grey, Turn is off and the line reads "Held by: " and the words the rule has in the list, such as "Line 6 is horizontal"; without the rule both are available; the second is refused with the reason under the field, and the sketch is unchanged.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Enter holds the angle that is shown
+verifies: [C4, C6, C9]
+---
+
+Framework: Qt Test.
+
+**Given** a hexagon of width 40 mm centred at (10, 5), first corner at 0°, its angle free.
+
+**When** Angle gets the focus and is left; Enter is pressed in it twice; 15*3 is entered; Turn is clicked; 400 is entered.
+
+**Then** leaving adds no rule; the first Enter adds one and the second none; the first corner is at 45° after the formula and at 75° after Turn, where the field shows 75°; 400 is refused with the reason under the field, and the first corner stays at 75°.
--- a/prose.md
+++ b/prose.md
@@ -9 +9,2 @@
 - TC-3 (GoogleTest): A held angle stays through other changes.
+- TC-4 (Qt Test): Enter holds the angle that is shown.
```
