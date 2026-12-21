---
id: R-PRT-003.CR-1
target: R-PRT-003
kind: correction
version: 0.20.1
date: 2026-12-20
issue: "#48"
summary: "as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker"
from: a11962c11e93
to: 135b9f7af750
---

## Clauses

@ C1 edit
~ A-PRT-1 MUST compare the bounding box of every body [-with-]{+of+} the [-print-]{+project,+} [-process,-]{+as+} [-in its chosen orientation-]{+modelled+} and turned 0° or 90° about the vertical, with the chosen printer's build volume, and report it as fitting when every side is at most the volume's plus 0.01 mm.
@ C2 edit
~ A-PRT-1 MUST report, for a body that does not fit, each axis that is exceeded and the excess in {+mm, rounded to 0.01 +}mm.
@ C4 edit
~ A-PRT-1 MUST redo the check after every change of a [-body, its orientation, its process-]{+body+} or the [-printer.-]{+printer, once the model has been rebuilt.+}
@ C5 edit
~ A-UI-1 MUST show the result in the status bar of the Model and Print [-tabs,-]{+tabs of a 3D print project, for the first body that does not fit with the number of others that do not,+} and outline every body that does not fit in red.
@ C6 edit
~ A-UI-1 MUST offer "Split for [-printing"-]{+printing", which starts the Split tool on the first body that does not fit,+} and [-"Orient"-]{+"Orient", unavailable with "Comes in a later version",+} with every result that does not fit.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Every body that will be printed is compared with the printer's build volume, in the orientation chosen for it and turned a quarter turn if that helps. If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient; if standing it another way would do, it says "fits if turned". The check runs again after each change to the body, its orientation, its process or the printer. Without a printer it asks for one.
+**Requirement.** Every body of the project is compared with the printer's build volume, as it is modelled and turned a quarter turn if that helps (until bodies get a print process and an orientation of their own). If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient (Orient comes in a later version); with several bodies too big, the line names the first and counts the others ("· 2 more do not fit"); if standing it another way would do, it says "fits if turned". The check runs again after each change to a body or the printer, once the model is rebuilt. Without a printer it asks for one, and clicking the line opens the printer picker. The line is in the status bar of 3D print projects only.
 
```
