---
id: R-XCH-002.CR-1
target: R-XCH-002
kind: correction
version: 0.20.5
date: 2026-12-21
issue: "#51"
summary: "as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues"
from: 69850da634d3
to: 89ff04becc74
---

## Clauses

@ C2 edit
~ A-XCH-1 MUST join vertices closer than 0.001 mm before the [-check.-]{+check, and take out the triangles that have no area afterwards.+}
@ C3 edit
~ A-XCH-1 MUST NOT write a body that fails, and report its name and the positions of its open [-edges.-]{+edges; a body whose step failed is not written either, and the reason is given instead of its last good shape.+}
@ C5 edit
~ A-UI-1 MUST show the open edges in the viewport on [-request.-]{+request, until Esc or the next change of the bodies.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** the finished models of the 3D print tutorials available at this stage.
-**When** every printed body is exported in each preset and read by the checker.
+**When** every printed body is exported in each preset and read by the checker; until tutorials bring models of their own, the models of the naming corpus stand for them.
 **Then** the checker reports 0 disconnected edges, 0 degenerate facets and 0 reversed normals for every file.
```
