---
id: R-ASM-010.CR-2
target: R-ASM-010
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: 64093207be67
to: d2ec2317266a
---

## Clauses

@ C10 insert after C9
+ A-ASM-1 MUST count the placings of a part in one way for the parts list, the cut list, the lumber order, the sheet layout, the plan set, the print quantities and the export by process: each placing, mirrored and patterned copies and those in sub-assemblies included, a copy inside a part times the placings of its part, and each part once while nothing is placed.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: One number in every list
+verifies: [C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** random projects with parts placed several times, also mirrored, patterned and in sub-assemblies, and some parts not placed.
+
+**When** the parts list, the cut list, the lumber order, the sheet layout and the plan set are worked out.
+
+**Then** every part has the same quantity in all of them, and each names the same parts as not placed; with nothing placed, each part counts once.
--- a/prose.md
+++ b/prose.md
@@ -8,4 +8,5 @@
 - The app window must filter the tree of the Assembly tab by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
+- The assembly solver must count the placings of a part in one way for every list that gives a quantity, so that the parts list, the cut list, the lumber order, the sheet layout, the plan set, the print quantities and the export by process agree: each placing counts, mirrored and patterned copies and those in sub-assemblies included, and a copy inside a part counts times the placings of its part. While nothing is placed, each part counts once.
 
-**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables do not exist yet (#123). The tree of the Model tab has its own filter for one process (R-FAB-004).
+**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables do not exist yet (#123). The tree of the Model tab has its own filter for one process (R-FAB-004). One count for all lists was added in #418: before, only this list followed the placings, and a member who placed a leg four times bought wood for one.
 
```
