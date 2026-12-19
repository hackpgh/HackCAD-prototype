---
id: R-APP-011.CR-2
target: R-APP-011
kind: correction
version: 0.15.2
date: 2026-12-18
issue: "#252"
summary: "as built (#252): the summary counts solid bodies only; a selected sketch alone leaves it blank (C2); TC-5"
from: 9091d28de5ca
to: 34cf236cf7c8
---

## Clauses

@ C2 edit
~ A-UI-1 MUST show a summary of the selection: the number and kind of items, with the area of faces and the length of [-edges.-]{+edges, counting as bodies only solid bodies, so that a selection of sketches alone leaves the summary blank.+}

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A selected sketch is no body
+verifies: [C2]
+---
+
+Qt Test, shell.
+
+**Given** a project with a 40 × 40 × 10 mm extrude and a sketch, outside sketch mode.
+**When** the sketch alone is selected; then the extrude's body is added; then the sketch with the top face.
+**Then** the summary is blank and hidden; then it reads "1 body"; then "1 face · 1,600 mm²".
+
+Test: `status_bar_test` `aSketchIsNoBody`.
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+**The summary counts solids (#252).** A sketch selected outside sketch mode is not a body: the summary counts it as nothing, so a sketch alone leaves it blank, as an empty selection does.
+
 **Rationale.** Members should never wonder whether their work is safe.
```
