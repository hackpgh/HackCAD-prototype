---
id: R-ELEC-022.CR-1
target: R-ELEC-022
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): KiCad 9 and 10; what is not taken over is named; when a reload starts and waits; what a copy leaves out; Link a KiCad file works; the link is kept with the board"
from: c3582a00dc3e
to: b9323e1374ca
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+The copied parts join the project's netlist. Each is a block of the same height; the 3D model from KiCad is not taken over. The copy lies around its own centre, like a drawn board. A board whose traces were left out because there are too many cannot be copied, and the message says so.
+
 **Rationale.** The link is read-only so that there is one master. A copy is the deliberate way out (SRC-19#p5). Two copper layers are the limit of HackCAD's board tool.
```
