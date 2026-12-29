---
id: A-ASM-1.CR-1
target: A-ASM-1
kind: correction
version: pending
date: 2026-12-28
issue: "#102"
summary: "as built (#102): two flat lists of instances and sub-assemblies, a part made once and placed by a turn and a shift; no joints yet"
from: de1f562ce55b
to: 4cbbabce4fb5
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 The component also answers questions about the whole: what overlaps, what order it explodes in, and what to buy, print and cut, grouped by fabrication process. The 16 ms target for a dragged joint is assumed from the sketch budget; the sources ask only that 500 parts stay interactive (SRC-15#p21).
+
+**As built.** `src/core/assembly` has the instances and the sub-assemblies: `instance.h` for what the project keeps, `instances.h` for the ways to a part through the sub-assemblies, `instance_commands.cpp` for the commands and `instance_views.cpp` for the view `assembly`. The project keeps two flat lists, `instances` and `assemblies`. The bodies of a part are made once; placing it adds a turn and a shift for the view and for a STEP file, which writes each part once and names it at every place. Joints, positioning, interference, the exploded view and the bill of materials come later, so an instance stays where it is put.
```
