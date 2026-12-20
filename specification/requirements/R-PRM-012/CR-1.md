---
id: R-PRM-012.CR-1
target: R-PRM-012
kind: revision
version: 0.19.14
date: 2026-12-20
issue: "#46"
summary: "as built (#46): the condition sits on the Magnet holes cut that a pattern of steps repeats; replacement by another parameter; Only when on the history menu, disabled with a reason where no panel exists; Off at the moment above the row"
from: 7c3fb8774115
to: 82e1bd05e3eb
---

## Clauses

@ C7 edit
~ A-PRM-1 MUST count a condition as a use of its parameter, and on replacement by its value remove the condition when it was met and suppress the feature when it was [-not.-]{+not; on replacement by another parameter, that parameter becomes the condition.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a 2 × 1 bin with a pattern of eight Ø6 × 2 holes, with the condition magnets = yes.
+**Given** a 2 × 1 bin with a flat Ø6 × 2 cut called Magnet holes, repeated four by two by a pattern of steps, the cut with the condition magnets = yes.
 
@@ -12,2 +12,2 @@
 
-**Then** the volume grows by 8 × π × 9 × 2 = 452.39 mm³ within 0.1 and then returns to the first value, and the holes' faces have the same names as before.
+**Then** the volume grows by 8 × π × 9 × 2 = 452.39 mm³ within 0.1 and then returns to the first value, and the holes' faces have the same names as before; while the holes are off the pattern is "not built, because Magnet holes is off".
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a chamfer on the edges of those holes.
+**Given** a chamfer on the rim of the first hole.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** the pattern, suppressed, with magnets = yes.
+**Given** Magnet holes with the condition magnets = yes, and Magnet holes and the pattern suppressed by hand.
 
@@ -12,2 +12,2 @@
 
-**Then** the pattern is not built at any time.
+**Then** the holes are not built at any time, and their state says suppressed, not off.
--- a/TC-4.md
+++ b/TC-4.md
@@ -12,2 +12,2 @@
 
-**Then** the first is refused with "A condition needs a yes/no parameter"; afterwards the pattern has no condition and is suppressed.
+**Then** the first is refused with "A condition needs a yes/no parameter"; afterwards Magnet holes has no condition and is suppressed. Replaced while met, the condition goes and the holes stay on; replaced by lid, lid is the condition.
```
