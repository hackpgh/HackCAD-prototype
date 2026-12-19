---
id: R-TYPE-017.CR-3
target: R-TYPE-017
kind: revision
version: 0.14.9
date: 2026-12-18
issue: "#249"
summary: "as built (#249): a selected finished sketch counts as a sketch, which Sketch, Extrude, Revolve, Sweep, Loft and Measure use (R-TYPE-017 C7); Extrude starts on its material regions (R-FEAT-002 C10)"
from: c7f70ac24458
to: 2906f09145e6
---

## Clauses

@ C7 insert after C6
+ A-UI-1 MUST count a finished sketch in the selection as something Sketch, Extrude, Revolve, Sweep, Loft and Measure can use, and no other common tool.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A selected sketch keeps the tools that make it a part
+verifies: [C3, C7]
+---
+
+Framework: Qt Test (sketch_tools_test aSelectedSketchCanBeMadeAPart).
+
+**Given** a new project of each of the four types with one part and only a sketch on the Top plane: a 100 × 60 mm rectangle with four circles inside it.
+
+**When** the sketch is selected, as the model tree, the Sketches tab or a click on its drawing selects it.
+
+**Then** Extrude (named Extrude, not Push-pull), Revolve, Sweep and Loft are enabled and among the tools the toolbar offers, in every type.
--- a/prose.md
+++ b/prose.md
@@ -11 +11,3 @@
 - TC-3 (Qt Test): A narrow window keeps the common tools.
+
+A finished sketch that is selected counts as a sketch, not as a body (C7): the tools that turn a sketch into a part stay on offer, while those that work on bodies, such as Pattern, Mirror and Combine, are left out until a body is selected (#249).
```
