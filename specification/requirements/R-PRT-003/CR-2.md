---
id: R-PRT-003.CR-2
target: R-PRT-003
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
from: 135b9f7af750
to: b9755be45ebe
---

## Clauses

@ C1 edit
~ A-PRT-1 MUST compare the bounding box of every {+printed +}body of the [-project,-]{+project (R-FAB-002.C3),+} as modelled and turned 0° or 90° about the vertical, with the chosen printer's build volume, and report it as fitting when every side is at most the volume's plus 0.01 mm.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Every body of the project is compared with the printer's build volume, as it is modelled and turned a quarter turn if that helps (until bodies get a print process and an orientation of their own). If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient (Orient comes in a later version); with several bodies too big, the line names the first and counts the others ("· 2 more do not fit"); if standing it another way would do, it says "fits if turned". The check runs again after each change to a body or the printer, once the model is rebuilt. Without a printer it asks for one, and clicking the line opens the printer picker. The line is in the status bar of 3D print projects only.
+**Requirement.** Every body that is printed is compared with the printer's build volume, as it is modelled and turned a quarter turn if that helps. Bodies that are cut, bought or only references are not. If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient (Orient comes in a later version); with several bodies too big, the line names the first and counts the others ("· 2 more do not fit"); if standing it another way would do, it says "fits if turned". The check runs again after each change to a body or the printer, once the model is rebuilt. Without a printer it asks for one, and clicking the line opens the printer picker. The line is in the status bar of 3D print projects only.
 
```
