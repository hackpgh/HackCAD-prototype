---
id: R-XCH-008.CR-2
target: R-XCH-008
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
from: e409b153e467
to: cfcbf4220c20
---

## Clauses

@ C7 edit
~ A-XCH-1 MUST leave reference meshes out of every export and parts [-list.-]{+list, but for the export of that one body alone when the member picked it (R-FAB-002.C1).+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** STL, OBJ and 3MF meshes of up to 2 million triangles (limit assumed) come in as reference bodies. STL and OBJ files do not say which units they use, so the app asks, suggests millimetres and shows the resulting size. A reference is grey and 40 % opaque with a lock icon. It can be moved, hidden and removed, but not cut, joined or filleted; trying gives a reason. Sketches and features can snap to its points (assumed, so that parts can be fitted to it). It is stored in the project, and never exported or listed as something to make.
+**Requirement.** STL, OBJ and 3MF meshes of up to 2 million triangles (limit assumed) come in as reference bodies. STL and OBJ files do not say which units they use, so the app asks, suggests millimetres and shows the resulting size. A reference is grey and 40 % opaque with a lock icon. It can be moved, hidden and removed, but not cut, joined or filleted; trying gives a reason. Sketches and features can snap to its points (assumed, so that parts can be fitted to it). It is stored in the project, and never exported or listed as something to make, unless the member picks it and exports it alone.
 
```
