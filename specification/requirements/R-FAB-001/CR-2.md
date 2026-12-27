---
id: R-FAB-001.CR-2
target: R-FAB-001
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 10778d1960b4
to: d80fb49b236e
---

## Clauses

@ meta.source
- [F-FAB-1.C1, F-FAB-1.C4, F-FAB-1.AC1, F-FAB-1.AC4]
+ [F-FAB-1.C1, F-FAB-1.C4, F-FAB-1.AC1, F-FAB-1.AC4, F-FAB-1.AC5]

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: One process in the tree
+verifies: [C7]
+---
+
+Qt Test. Automated: shell test `process_chips_test.theFilter`.
+
+**Given** a model tree with bodies of all seven processes,
+**when** print is chosen above the tree, another print body is made, and "Show all" is clicked,
+**then** only the print bodies are listed, the new one among them, under "Showing print only", and then all are listed again.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: A library entry that names no process
+verifies: [C3]
+---
+
+GoogleTest. Automated: core test `body_process.a_library_part_that_does_not_say`.
+
+**Given** a library entry that names no process, once built in and once a member's own,
+**when** each is inserted as Part in a 3D print project,
+**then** the first is bought and the member's own print.
```
