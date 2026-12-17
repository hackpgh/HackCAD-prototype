---
id: R-PRM-001.CR-2
target: R-PRM-001
kind: revision
version: 0.10.35
date: 2026-12-17
issue: "#29"
summary: "as built (#29): extrude and push-pull work on one body; a minus on One side turns the direction round; =name makes a parameter in the field; a fraction with a unit is one number; the operation is a drop-down; Esc closes the properties over the view first"
from: 4ef07f778a84
to: 1b8861c8cf5b
---

## Clauses

@ C5 edit
~ A-PRM-1 MUST read `1 3/8` and, as the whole content of a field, `1-3/8` as one and three [-eighths.-]{+eighths, and a fraction written without spaces and followed by a unit, `1/2 in`, as one number of that unit.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,6 +8,6 @@
 
-**Given** an inch project with a = 3.
+**Given** an inch project with a = 3, and a millimetre project.
 
-**When** the fields 1 3/8, 1-3/8, 3/4, 2 1/2 and a - 3/8 are read.
+**When** the fields 1 3/8, 1-3/8, 3/4, 2 1/2 and a - 3/8 are read in the first; 1/2 in + 2mm, -3/8 in, 1 1/2 in, 3/4" and 6/4 in the second.
 
-**Then** the values are 1.375, 1.375, 0.75, 2.5 and 2.625.
+**Then** the values are 1.375, 1.375, 0.75, 2.5 and 2.625; then 14.7, −9.525, 38.1, 19.05 and 1.5; 3 / 2 in, with spaces, is still refused as a plain number divided by a length.
```
