---
id: R-LIB-014.CR-1
target: R-LIB-014
kind: revision
version: pending
date: 2026-12-25
issue: "#66"
summary: "as built (#66): parts of a length with ends that move, repeated cuts, counts and the process cut; the holes of a rail; the datasheet reminder also for parts cut to length"
from: 10b9a1649ee6
to: daf2380e4b8a
---

## Clauses

@ C6 insert after C5
+ A-LIB-1 MUST give a rail as many mounting holes as fit on its length, with the same distance from both ends, and cut the same holes into the host.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: Holes of a rail
+verifies: [C6]
+---
+
+GoogleTest.
+
+**Given** an MGN9 rail as Footprint on a plate, whose holes are 20 mm apart.
+
+**When** its length is set to 10, 34, 35, 100, 300 and 1,000 mm.
+
+**Then** rail and plate have 1, 1, 2, 5, 15 and 50 holes, and the first and the last are equally far from the ends.
```
