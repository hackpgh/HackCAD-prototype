---
id: SCR-WOOD-09.CR-4
target: SCR-WOOD-09
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): by process writes cut-list.csv for the cut group; the plans are still missing from it"
pins: [definition@0.12.3]
from: e1620d76f8fd
to: 718eadc16347
---

## Clauses

@ E4 edit
~ By process | export window, a window of its own | one row per process with its bodies and its files: "Cut · ‹n› parts · [-cut-list.csv, plans.pdf",-]{+cut-list.csv",+} "Laser · 1 part · ‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf"; a project with a circuit or a board also has "Electronics · 1 list · wiring-list.csv"; the names of the bodies stand under the title
@ S3 edit
~ state nothing to write: a group has no file format yet or no parts ready → its row is grey with the reason below it: "Nothing to write yet: HackCAD cannot make [-these-]{+this+} [-2 files-]{+file+} yet."; the other rows can be exported

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -82,3 +82,3 @@
       VStack(spacing: 0) {
-        ExportRow(process: "cut", title: "Cut · 12 parts · cut-list.csv, plans.pdf", bodies: "Cabinet × 5, Drawers × 3, Pod × 4", reason: "Nothing to write yet: HackCAD cannot make these 2 files yet.")
+        ExportRow(process: "cut", title: "Cut · 12 parts · cut-list.csv", bodies: "Cabinet × 5, Drawers × 3, Pod × 4")
         ExportRow(process: "laser", title: "Laser · 1 part · Acrylic, 1-8 in.dxf", bodies: "Pod face")
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-The menu is a normal menu of the system, not a card in the view, so that it can be used with the arrow keys and closes with Esc. The export has a window of its own, reached from the File menu like Batch export, because it takes no selection and no format. A row stays grey until HackCAD can make its files: the cut list, the plans, the wiring list and the pattern of a casting come with their own tools.
+The menu is a normal menu of the system, not a card in the view, so that it can be used with the arrow keys and closes with Esc. The export has a window of its own, reached from the File menu like Batch export, because it takes no selection and no format. A row stays grey until HackCAD can make its files: the wiring list and the pattern of a casting come with their own tools, and the plans join the cut list once HackCAD can draw them.
```
