---
id: R-ELEC-020.CR-3
target: R-ELEC-020
kind: clarification
version: pending
date: 2027-01-01
issue: "#117"
summary: "as built (#117): the reader was compared with 39 boards that KiCad itself saved, and missing 3D models come last in the list of what was not taken over"
from: 703d586ea3df
to: 6c0e114d3892
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7,3 +7,3 @@
 - A damaged file, or one whose board outline is not closed, is refused with the place, and nothing is added.
-- What is in the file but not taken over is named with its kind and its place, for example a loose line on the outline layer, an unknown layer, a copper area or a 3D model that is not on this computer.
+- What is in the file but not taken over is named with its kind and its place, for example a loose line on the outline layer, an unknown layer, a copper area or a 3D model that is not on this computer. Missing 3D models come last, for the list ends after 200 things and a large board can miss a model for every part.
 - The file is read by a process of its own with limits on size, depth and counts. Above 400 pad holes none of them is cut into the 3D board, and above 20,000 pieces the traces are left out; both are said.
@@ -16,2 +16,2 @@
 
-**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b. The sample files were written for the tests from the public description of the format; no file saved by KiCad itself has been tried.
+**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b. The sample files were written for the tests from the public description of the format; the repository holds no file of somebody else. By hand, 39 demo boards that KiCad itself saved (branches 9.0 and 10.0 of its source, 2027-01-01) were compared with what an independent script finds in them: 38 are read, with the same outline, holes, pads and sides; one is damaged as published and is refused.
```
