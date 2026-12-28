---
id: SCR-WOOD-09.CR-5
target: SCR-WOOD-09
kind: correction
version: pending
date: 2026-12-28
issue: "#82"
summary: "as built (#82): the plans exist: Plan set in the bar of Drawing, plans.pdf in Export by process, Print order opens the plans with the exploded sheet, and in the window the number of pages, the keys that move a sheet and the parts that cannot be computed"
pins: [definition@0.12.3]
from: 718eadc16347
to: 7820df6a1e63
---

## Clauses

@ E4 edit
~ By process | export window, a window of its own | one row per process with its bodies and its files: "Cut · ‹n› parts · [-cut-list.csv",-]{+cut-list.csv, plans.pdf",+} "Laser · 1 part · ‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf"; a project with a circuit or a board also has "Electronics · 1 list · wiring-list.csv"; the names of the bodies stand under the title

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -82,3 +82,3 @@
       VStack(spacing: 0) {
-        ExportRow(process: "cut", title: "Cut · 12 parts · cut-list.csv", bodies: "Cabinet × 5, Drawers × 3, Pod × 4")
+        ExportRow(process: "cut", title: "Cut · 12 parts · cut-list.csv, plans.pdf", bodies: "Cabinet × 5, Drawers × 3, Pod × 4")
         ExportRow(process: "laser", title: "Laser · 1 part · Acrylic, 1-8 in.dxf", bodies: "Pod face")
```
