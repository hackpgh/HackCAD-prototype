---
id: R-SKT-012.CR-2
target: R-SKT-012
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: 5a63a446432d
to: 1367682a59e8
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: A spline that meets a line becomes tangent by itself
+verifies: [C8]
+---
+
+Framework: GoogleTest (`sketch_spline` or `sketch_suggest`; the test is not written yet, see the issue filed in the audit #168).
+
+**Given** a line ending at (0,0) along the X axis.
+
+**When** a spline is drawn that starts at (0,0) and whose second point is placed so that its start direction is 2° off the line's, and again with 5° off.
+
+**Then** with 2° off the sketch holds a tangent rule between the line and the spline, and with 5° off it holds none.
--- a/prose.md
+++ b/prose.md
@@ -15 +15,2 @@
 - TC-7 (Qt Test): A closed spline.
+- TC-8 (GoogleTest): A spline that meets a line becomes tangent by itself.
```
