---
id: R-SKT-036.CR-1
target: R-SKT-036
kind: correction
version: 0.10.36
date: 2026-12-17
issue: "#26"
summary: "as built (#26): a group is one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group, also for a chamfer; badges only while the shape is selected and no tool is on; colours after A and B; the refusal is said under the field; Own value offered beside Make equal; the panel above the rules"
from: 04ecbdf6d464
to: 84efdfbb61d0
---

## Clauses

@ C3 edit
~ A-UI-1 MUST mark the corners and the side in [-red-]{+red, say "Too large: the corners take more than their side" under the field,+} and show "Largest that fits: " with the value as a button.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the field, the corners and the two 105 sides are red, the button reads "Largest that fits: 52.5" and the radii are still 12; after the click they are 52.5 and nothing is red.
+**Then** the field says "Too large: the corners take more than their side", the four corners and the two 105 sides are marked red, the button reads "Largest that fits: 52.5" and the radii are still 12; after the click they are 52.5, nothing is marked and the button is gone.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Two corners on one side cannot take up more than the side's length. When a value is too large, the corners and the side turn red and the card offers the largest value that fits, for example "Largest that fits: 52.5" for two equal corners on a 105 mm side. Clicking it fills it in. The former value stays in force until then.
+**Requirement.** Two corners on one side cannot take up more than the side's length. When a value is too large, the corners and the side turn red, the field says "Too large: the corners take more than their side", and the panel offers the largest value that fits, for example "Largest that fits: 52.5" for two equal corners on a 105 mm side. Clicking it fills it in. The former value stays in force until then.
 
```
