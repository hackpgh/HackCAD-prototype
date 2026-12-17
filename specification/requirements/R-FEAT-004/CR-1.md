---
id: R-FEAT-004.CR-1
target: R-FEAT-004
kind: revision
version: 0.10.35
date: 2026-12-17
issue: "#29"
summary: "as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first"
from: 555eb9afdbab
to: b3ee0d34512f
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,6 +8,6 @@
 
-**Given** the router table sketch with two 3/4 in slots.
+**Given** a block 40 × 20 × 10 mm with a sketch on its top of two round slots of radius 3 mm.
 
-**When** one slot is clicked, E pressed, Yes clicked, −3/8 in typed and Enter pressed; later one slot is made 1 in wide.
+**When** one slot is clicked after E, Yes clicked, Cut chosen, −3/8 in typed and Enter pressed; later the other slot is given a radius of 4 mm.
 
-**Then** the card reads "Select the matching one too?"; both slots are 3/8 in deep in one step; after the change both are still cut. A second run without an answer, typing at once, closes the card and cuts one slot.
+**Then** the card reads "Select the matching one too?"; both slots are 3/8 in deep in one step; after the change both are still cut, the second at its new size. A second run without an answer, typing at once, closes the card and extrudes one slot.
```
