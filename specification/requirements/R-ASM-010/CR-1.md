---
id: R-ASM-010.CR-1
target: R-ASM-010
kind: revision
version: pending
date: 2026-12-30
issue: 104
summary: "as built (#104): no Not decided group, as every body has a process; parts that are not counted are named; belts with spare, no cables yet; the filter is on the tree of the Assembly tab"
from: 5a56a9f99086
to: 64093207be67
---

## Clauses

@ meta.design
- [SCR-ASM-03.E1, SCR-ASM-03.E2, SCR-ASM-03.E3, SCR-ASM-03.E4, SCR-ASM-03.E5, SCR-ASM-03.S1, SCR-ASM-03.S2, SCR-ASM-01.E6]
+ [SCR-ASM-03.E1, SCR-ASM-03.E2, SCR-ASM-03.E3, SCR-ASM-03.E4, SCR-ASM-03.E5, SCR-ASM-03.S2, SCR-ASM-03.S3, SCR-ASM-01.E6]
@ C3 replace
- A-ASM-1 MUST list parts without a process first as "Not decided".
+ A-ASM-1 MUST name the drawn parts that are not placed while others are, and the parts that have no shape, instead of leaving them out silently.
@ C4 edit
~ A-ASM-1 MUST list cut length for stock parts, and the [-lengths-]{+length to buy+} of [-belts-]{+an+} [-and-]{+open+} [-cables-]{+belt+} with [-their-]{+its+} spare.
@ C9 edit
~ A-UI-1 MUST filter the [-model-]{+tree+} [-tree-]{+of the Assembly tab+} by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a sub-assembly with 4 screws placed twice, 2 more screws outside it, and a part without a process.
+**Given** a sub-assembly with 4 screws placed twice, 2 more screws outside it, and a part that was drawn but never placed.
 
@@ -12,2 +12,2 @@
 
-**Then** 10 screws are in one row, and the part is first under "Not decided".
+**Then** 10 screws are in one row, and the part is named as not counted.
--- a/prose.md
+++ b/prose.md
@@ -3,9 +3,9 @@
 - The assembly solver must group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
-- The assembly solver must leave out reference bodies and parts inserted in Reference mode, and must list parts without a process first as "Not decided".
-- The assembly solver must list cut length for stock parts, and the lengths of belts and cables with their spare.
+- The assembly solver must leave out reference bodies and parts inserted in Reference mode, and must name the drawn parts that are not placed while others are, and the parts that have no shape, instead of leaving them out silently.
+- The assembly solver must list cut length for stock parts, and the length to buy of an open belt with its spare.
 - The drawing engine must print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more, and must repeat the group's heading on further pages.
 - The importer and exporter must write the same rows as CSV with a header row, and must write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
-- The app window must filter the model tree by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
+- The app window must filter the tree of the Assembly tab by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
 
-**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed.
+**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables do not exist yet (#123). The tree of the Model tab has its own filter for one process (R-FAB-004).
 
```
