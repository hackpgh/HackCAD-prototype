---
id: R-CAM-025.CR-3
target: R-CAM-025
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the summary says when no air-cut test confirms the machine"
from: 86ebae928041
to: 8e174567a69d
---

## Clauses

@ C7 edit
~ A-CAM-3 MUST start every file with comments that give: the project and job, the setup and file number, the machine,{+ that no air-cut test confirms the machine, as long as none does,+} the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 - The profile store must ship a generic RS-274 template that uses only G0, G1, G2, G3, G4, G17, G20, G21, G54, G90, G94, M0, M3, M5 and M2, and must not use canned drilling cycles or M6 in it.
-- The G-code post must start every file with comments that give: the project and job, the setup and file number, the machine, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
+- The G-code post must start every file with comments that give: the project and job, the setup and file number, the machine, that no air-cut test confirms the machine, as long as none does, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
 - The G-code post must turn project names, tool names and every other text from the member into plain ASCII without round brackets, semicolons, percent signs or line breaks before writing them into a comment.
```
