---
id: SCR-SKETCH-01.CR-2
target: SCR-SKETCH-01
kind: correction
version: 0.6.5
date: 2026-12-15
issue: "#14"
summary: "as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick"
pins: [definition@0.4.0]
from: e10a77942c37
to: 389f904d43fb
---

## Clauses

@ I9 insert after I8
+ S or Sketch with nothing selected: the three planes are shown, and the next click on a flat face or a plane starts the sketch there; a face in front of or behind a plane is taken before the plane; Esc ends picking

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 SRC-18 names R for Rectangle while SRC-16 and SRC-20 name Q; both keys work. Esc and Enter both finish a sketch, as the sources say, once no tool is active.
+
+With nothing selected, the tool asks instead of refusing: what lies under the pointer lights up, and the hint bar says what to click. While a sketch is open the tools of the Model toolbar are unavailable and say "Finish the sketch first". Choosing another workspace finishes the sketch.
```
