---
id: R-CAM-031.CR-2
target: R-CAM-031
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): test cases for what a project keeps of a picture, what is told, and a model that changes afterwards"
from: 28a61c61fd47
to: f64c76cfca10
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Without the file
+verifies: [C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a relief from a 16-bit picture of 300 x 120 pixels.
+
+**When** the project is saved, opened again without the picture, and the depth is halved.
+
+**Then** the volume is the same after opening, the new depth is made, and the samples that the project gives back are those of the picture.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: What is told
+verifies: [C12, C13]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a picture that is even but for one bright dot, a ramp, and a milling job around a relief.
+
+**When** the surfaces are made, and the job is looked at.
+
+**Then** the ramp is off by less than 0.000001 mm, the dot by about 5/9 of its height on less than 0.1 % of the area, and the job names the relief as not cut.
```
