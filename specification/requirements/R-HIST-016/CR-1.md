---
id: R-HIST-016.CR-1
target: R-HIST-016
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 50e9a02ba0c8
to: 4213ef21a4ce
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** A recorded drag in the app, with the number of rebuilds and the frame times.
+
+**As built.** Nothing of this requirement is built (#27 builds the background rebuild of R-HIST-002 under it). A drag now sends a command at each move, each of which stops the rebuild before it; there is no pause of 150 ms, no switch Result / At this step and no dashed outline. It comes with the Extrude tool and the history of the model (#29, #32).
```
