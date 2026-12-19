---
id: R-TYPE-017.CR-2
target: R-TYPE-017
kind: correction
version: 0.14.8
date: 2026-12-18
issue: "#243"
summary: "as built (#243): Mirror is common beside Pattern (SCR-MODEL-11 I1), eleven tools; Parameters, which the app adds, follows the type's own tools and goes into More first; TC-2 with tool pictures hidden; no separator between common and own tools"
from: ebb3d11938fc
to: c7f70ac24458
---

## Clauses

@ C1 edit
~ A-PROF-1 MUST ship one list of common tools, shared by every project type, as data: `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, {+`mirror`, +}`combine` and `measure`, in this order.
@ C3 edit
~ A-UI-1 MUST offer, in the Model set of the toolbar of every project type while "Show all tools" is off, the common tools first, then the type's own tools, {+then those the app adds to the Model set (such as Parameters), +}each tool once, of each only those that can use the selection (R-TYPE-006 C3).
@ C4 edit
~ A-UI-1 MUST move the type's own tools{+ and those the app adds+} into "More ▾", last first, before any common tool, when the toolbar has no room for all of them.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the common list is exactly `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, `combine`, `measure`; no built-in profile lists any of them, and each lists exactly the tools of C2; the space profile's tools are `sketch` once, among the common tools, and then `joinery`.
+**Then** the common list is exactly `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, `mirror`, `combine`, `measure`; no built-in profile lists any of them, and each lists exactly the tools of C2; the space profile's tools are `sketch` once, among the common tools, and then `joinery`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a window 1600 px wide, and a new project of each of the four types with nothing selected and "Show all tools" off.
+**Given** a window 1600 px wide, and a new project of each of the four types with nothing selected, "Show all tools" off and tool pictures hidden (seventeen cards need more room).
 
@@ -12,2 +12,2 @@
 
-**Then** each toolbar begins Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine, Measure, followed by that type's own tools, none twice, none in "More ▾"; with the face selected only the tools that can use a face show, the common ones first; with all tools shown the All crafts group begins with the ten common tools in that order.
+**Then** each toolbar begins Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure, followed by that type's own tools and then Parameters, none twice, none in "More ▾"; with the face selected only the tools that can use a face show, the common ones first; with all tools shown the All crafts group begins with the eleven common tools in that order.
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** Exploded view, then Arrange, then Joinery, then Cut from stock move into "More ▾" before any common tool does; only when all four are there does Measure follow, then Combine.
+**Then** Parameters, then Text, Exploded view, Arrange, Joinery and Cut from stock move into "More ▾" before any common tool does; only when all of them are there does Measure follow, then Combine.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Ten modelling tools are common to every project type: Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine and Measure. They are one shared list in the data, and the Model toolbar of every type shows them first, then the type's own tools. Where the toolbar is too narrow, the type's own tools go into "More ▾" before any of them.
+**Requirement.** Eleven modelling tools are common to every project type: Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine and Measure. Mirror shares its tool with Pattern and Combine (SCR-MODEL-11 I1), so it stands beside them. They are one shared list in the data, and the Model toolbar of every type shows them first, then the type's own tools. Where the toolbar is too narrow, the type's own tools go into "More ▾" before any of them.
 
```
