---
id: R-APP-006.CR-2
target: R-APP-006
kind: correction
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): a test of the question that the app asks"
from: fb929f5f36de
to: 3595078d3292
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: The question in the app
+verifies: [C4]
+---
+
+Qt Test, shell.
+
+**Given** the start screen and a file of a newer format.
+**When** it is opened and "Cancel" chosen; then it is opened again and "Open" chosen.
+**Then** the question names the HackCAD version that made the file and says that it can be opened; after "Cancel" the start screen is still there; after "Open" the project is open.
```
