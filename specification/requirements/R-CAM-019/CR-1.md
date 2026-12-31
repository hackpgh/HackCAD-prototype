---
id: R-CAM-019.CR-1
target: R-CAM-019
kind: revision
version: pending
date: 2026-12-31
issue: 94
summary: "as built (#94): the depth in a layer name counts from the top of the blank as it lies and is always in mm, holes that go through have a layer of their own, operations that a drawing cannot show are named and an empty side is refused"
from: af23e11cb811
to: b000fcaefff2
---

## Clauses

@ C2 edit
~ A-XCH-1 MUST put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on [-OUTLINE-THROUGH.-]{+OUTLINE-THROUGH, or for a hole on its own such as DRILL-THROUGH; the depth counts from the top of the blank as it lies in that setup and is always given in mm.+}
@ C6 insert after C5
+ A-XCH-1 MUST name every operation that a drawing cannot show, such as a relief, and MUST refuse a side that cuts nothing.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,7 +3,8 @@
 - The importer and exporter must write one DXF or SVG file per setup, with the outlines as that side is seen from above and the setup's zero as the origin.
-- The importer and exporter must put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH.
+- The importer and exporter must put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH, or for a hole on its own such as DRILL-THROUGH; the depth counts from the top of the blank as it lies in that setup and is always given in mm.
 - The importer and exporter must write finished outlines, not toolpaths, and the pin holes on a layer of their own named PINS.
 - The importer and exporter must refuse to write an outline that is open by more than 0.001 mm, and must name the operation.
+- The importer and exporter must name every operation that a drawing cannot show, such as a relief, and must refuse a side that cuts nothing.
 
-**Rationale.** Per-side export with depth layers is a Must (MX-3, SRC-15#p20). The closing tolerance is the export pipeline's (SRC-15#p52).
+**Rationale.** Per-side export with depth layers is a Must (MX-3, SRC-15#p20). The closing tolerance is the export pipeline's (SRC-15#p52). As built (#94), a face operation is drawn as the edge of the blank, and a drawing shows the shape that is asked for, also where a round bit cannot reach a corner.
 
```
