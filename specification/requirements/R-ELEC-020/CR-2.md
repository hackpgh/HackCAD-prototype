---
id: R-ELEC-020.CR-2
target: R-ELEC-020
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): a board whose outline has a gap is refused with the place, other loose lines are named"
from: d471cd787833
to: 703d586ea3df
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,4 +6,4 @@
 - The project remembers the path, a content hash and the last loaded board. It therefore opens on a computer that does not have the KiCad file.
-- A damaged file is refused and nothing is added.
-- What is in the file but not taken over is named with its kind and its place, for example an outline that is not closed, an unknown layer, a copper area or a 3D model that is not on this computer.
+- A damaged file, or one whose board outline is not closed, is refused with the place, and nothing is added.
+- What is in the file but not taken over is named with its kind and its place, for example a loose line on the outline layer, an unknown layer, a copper area or a 3D model that is not on this computer.
 - The file is read by a process of its own with limits on size, depth and counts. Above 400 pad holes none of them is cut into the 3D board, and above 20,000 pieces the traces are left out; both are said.
```
