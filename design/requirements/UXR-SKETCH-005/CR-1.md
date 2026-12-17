---
id: UXR-SKETCH-005.CR-1
target: UXR-SKETCH-005
kind: correction
version: 0.8.16
date: 2026-12-17
issue: "#25"
summary: "as built (#25): the Guided · Standard switch in the hint bar under the view, following guided mode until chosen; the lines in the colour of defined sketch lines at 70 %; labels beside upright lines 4 px clear; the tests in Qt Test on the sketches they build"
pins: [definition@0.4.6]
from: 0f4c52cb428d
to: c22f4c206a9e
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The 100 ms are assumed.
+
+As built (#25): the highlight is shared with the list of rules, so hovering a row lights the group as well; in a test it appears within a few milliseconds.
```
