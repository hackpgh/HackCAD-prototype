---
id: R-ASM-006.CR-1
target: R-ASM-006
kind: correction
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them"
from: bee3a1048439
to: 7d6c61233dfd
---

## Clauses

@ C1 edit
~ A-ASM-1 MUST look for matches between the {+connectors of a library part +}dropped [-part's-]{+on+} [-connectors-]{+a placed part+} (shaft axes, hole patterns, faces) and [-geometry-]{+the flat face under the pointer with the holes of which the rim is+} within 20 px of [-the pointer.-]{+it.+}
@ C6 edit
~ A-ASM-1 MUST add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be [-loose.-]{+loose, while Assembly is shown, and leave out references, hidden parts, parts that share volume and parts whose automatic joint was deleted.+}
@ C7 edit
~ A-ASM-1 MUST remove the automatic joint when the member adds one of their own [-between-]{+for+} the [-two-]{+part+} [-parts.-]{+that it holds, or moves that part.+}
@ C8 edit
~ A-UI-1 MUST offer Make it move on every part in Model,{+ place the part when it is not placed yet,+} and open Assembly with the Joint panel and the part already picked as the moving part.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The assembly solver must look for matches between the dropped part's connectors (shaft axes, hole patterns, faces) and geometry within 20 px of the pointer.
+- The assembly solver must look for matches between the connectors of a library part dropped on a placed part (shaft axes, hole patterns, faces) and the flat face under the pointer with the holes of which the rim is within 20 px of it.
 - The assembly solver must order suggestions by the number of matching holes, then the matching shaft diameter, then the nearest face, and must add each suggestion turned by 90 degrees about its axis where the part allows it.
@@ -6,6 +6,6 @@
 - The assembly solver must cut missing holes into the host only on acceptance and only in Footprint mode, in the same undo step as the joint.
-- The assembly solver must add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose, and must remove the automatic joint when the member adds one of their own between the two parts.
-- The app window must offer Make it move on every part in Model, and open Assembly with the Joint panel and the part already picked as the moving part.
+- The assembly solver must add a fixed joint marked "added automatically" between two parts in contact when neither has a joint to the other and one would otherwise be loose. It looks for them while Assembly is shown, and leaves out references, hidden parts, parts that share volume and parts whose automatic joint was deleted. It must remove the automatic joint when the member adds one of their own for the part that it holds, or moves that part.
+- The app window must offer Make it move on every part in Model, place the part when it is not placed yet, and open Assembly with the Joint panel and the part already picked as the moving part.
 
-**Rationale.** Members rarely place a part by numbers (SRC-16#p14), and look for joints in Model (UF-17). The distance of 20 px and the order are assumed.
+**Rationale.** Members rarely place a part by numbers (SRC-16#p14), and look for joints in Model (UF-17). The distance of 20 px and the order are assumed. Only library parts have connectors, so a part drawn in the project gets no suggestions. Every suggestion is a fixed joint; its type can be changed afterwards.
 
```
