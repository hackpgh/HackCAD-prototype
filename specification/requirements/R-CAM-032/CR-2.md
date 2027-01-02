---
id: R-CAM-032.CR-2
target: R-CAM-032
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): test cases for what a project keeps of a picture, what is told, and a model that changes afterwards"
from: 5f758a602e93
to: f4e92ca98504
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A picture of the model as it was
+verifies: [C1, C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a dome on a plate, a flat underside, and a surface of 400 x 400 mm.
+
+**When** a relief is made from the dome and the dome is changed afterwards; the flat side is chosen; the large surface is measured every 0.1 mm.
+
+**Then** the relief stays as it was, the flat side is refused with the reason, and the large surface gets a coarser grid of at most 1 048 576 places.
```
