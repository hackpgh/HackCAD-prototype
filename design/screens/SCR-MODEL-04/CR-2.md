---
id: SCR-MODEL-04.CR-2
target: SCR-MODEL-04
kind: correction
version: 0.13.0
date: 2026-12-18
issue: "#34"
summary: "as built (#34): a Used by chip finishes the sketch, opens the step's panel and opens the sketch again when it closes (R-HIST-014 C2, SCR-MODEL-04 E5); no Fix on a red chip yet; a step no tool's panel can show is selected and shown (SCR-MODEL-02 I3); the model changes at OK or Back to latest"
pins: [definition@0.7.1]
from: 1d1bd7e0f103
to: eb18ec0d6654
---

## Clauses

@ E5 edit
~ Chip | one step | its name; a click {+finishes the sketch, +}opens the step's panel and {+opens +}the sketch [-stays-]{+again+} [-open-]{+when+} [-behind-]{+the+} [-it.-]{+panel closes.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The amber banner is the one sign that the member is in the past. The strip under the toolbar shows what is built on the open sketch, so that no one has to search the history for it.
+
+As built, the strip stands above the banner, and a chip finishes the sketch before the step's panel opens, because one tool works at a time; the sketch opens again when the panel closes. A red chip gives the reason beside the chips and in its tooltip, without Fix yet (I4).
```
