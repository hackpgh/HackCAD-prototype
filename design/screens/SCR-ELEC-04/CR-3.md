---
id: SCR-ELEC-04.CR-3
target: SCR-ELEC-04
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): the mockup of a linked board shows the line for what was not taken in two lines, and the file line in Add board is described without words of other parts"
pins: [definition@0.12.4]
from: 9908cdcec13d
to: 508fc26fecf6
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -55,4 +55,4 @@
     .id("E6")
-    Label("Not taken from the file:
-2 copper areas are not shown.").foregroundStyle(.secondary)
+    Label("Not taken from the file:").foregroundStyle(.secondary)
+    Label("2 copper areas are not shown.").foregroundStyle(.secondary)
     Spacer()
```
