---
id: R-FEAT-002.CR-2
target: R-FEAT-002
kind: revision
version: 0.14.9
date: 2026-12-18
issue: "#249"
summary: "as built (#249): a selected finished sketch counts as a sketch, which Sketch, Extrude, Revolve, Sweep, Loft and Measure use (R-TYPE-017 C7); Extrude starts on its material regions (R-FEAT-002 C10)"
from: ca0ccb172eb4
to: 41b075ecb522
---

## Clauses

@ C10 insert after C9
+ A-UI-1 MUST start Extrude, when a finished sketch with closed regions is selected, with that sketch's regions picked that lie inside an even number of its other regions' outer outlines, so that a plate with holes is picked without the discs that fill them.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Extrude starts on a selected sketch
+verifies: [C10]
+---
+
+Framework: Qt Test (sketch_tools_test aSelectedSketchCanBeMadeAPart).
+
+**Given** a new project of each type whose only step is a sketch on the Top plane: a 100 × 60 mm rectangle with four circles inside it, which makes five closed regions.
+
+**When** the sketch is selected and Extrude is chosen.
+
+**Then** Extrude is on with that sketch and one region picked: the rectangle with its four holes, not the discs inside them.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Volumes and bounding boxes against hand calculations.
+
+With a finished sketch selected, Extrude starts on it at once (C10): the regions that make material are picked, as an even-odd fill would show them, and the member can still click regions to add or take them out (#249).
```
