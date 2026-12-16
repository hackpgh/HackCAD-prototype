---
id: SCR-MODEL-01.CR-2
target: SCR-MODEL-01
kind: correction
version: 0.8.7
date: 2026-12-16
issue: "#27"
summary: "as built (#27): a worker thread rebuilds only what changed and keeps the last good model"
pins: [definition@0.4.3]
from: 34c8b68bea51
to: 1d3fa000ca1c
---

## Clauses

@ E5 edit
~ Last good model banner | {+a strip +}above the [-viewport-]{+viewport, which gets that much lower,+} while a step of [-the active-]{+any+} part is not built | "Showing the last good model · Shell 1 needs attention", {+under it the reason and what to do, +}with [-Fix.-]{+Fix; for several failed steps "Shell 1 and 2 more need attention"; without a last good model only "Shell 1 needs attention".+}
@ S2 edit
~ rebuilding: a thin progress line [-under-]{+at the lower edge of+} the toolbar after 300 [-ms;-]{+ms, filled by the steps that are done;+} the model stays usable.
@ S3 edit
~ a step failed: E5; the tree marks the part {+and the step +}with a warning [-triangle.-]{+triangle, and the steps that wait for it with a dashed circle; the tooltips give the reason.+}
@ S4 edit
~ a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to [-check".-]{+check"; while another step has failed it is not said.+}
@ I3 edit
~ Fix in E5 opens DLG-MODEL-01 for the first failed [-step.-]{+step; until that dialog exists, Fix is disabled and its tooltip says so.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The Model workspace is the everyday view: tree on the left, viewport in the middle, properties on the right, history below. This item covers only what modelling adds to the common window frame.
+
+The banner takes its own strip instead of covering the model, because the view is a native window that other controls cannot lie over. It speaks for every part of the project, not only an active one, so that no failure goes unseen.
```
