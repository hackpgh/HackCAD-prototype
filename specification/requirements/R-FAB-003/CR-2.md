---
id: R-FAB-003.CR-2
target: R-FAB-003
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 32d22b9f003d
to: 89537c73a654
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
+title: All or none, and the last folder
+verifies: [C7, C8]
+---
+
+GoogleTest and Qt Test. Automated: core test `process_export.reasons`; shell test `process_export_dialog_test.stoppedByCancel`. That the last export's quality and the printer's slicer are used is not tested.
+
+**Given** the mill stand,
+**when** the export is stopped while the files are made, and a group cannot be written,
+**then** nothing is written after a stop, and the group that fails leaves no file of its own while the others are written.
```
