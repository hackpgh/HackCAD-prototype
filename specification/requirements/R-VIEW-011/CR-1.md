---
id: R-VIEW-011.CR-1
target: R-VIEW-011
kind: correction
version: 0.14.2
date: 2026-12-18
issue: "#144"
summary: "as built (#144): TC-5 measures the rim of a cut 8 mm hole and deletes the cut, as HackCAD has no fillet yet; the test is named"
from: 73bd7040eaff
to: 6da1c9486984
---

## Clauses

(none)

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -8,4 +8,6 @@
 
-**Given** a saved project with a filleted box.
-**When** 100 measurements are asked, then the fillet is deleted and its former edge is measured.
+**Given** a saved project with a box with an 8 mm hole cut through it (HackCAD has no fillet yet; the cut stands in for it).
+**When** 100 measurements are asked, then the cut is deleted and the former edge of the hole is measured, by the name the first answer gave it.
 **Then** after the 100 the command log has the same length and the document is still unmodified; the last query returns an error naming the missing edge, with no value.
+
+Test: `measure_view_test` `asking_changes_nothing`.
```
