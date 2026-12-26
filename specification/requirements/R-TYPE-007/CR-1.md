---
id: R-TYPE-007.CR-1
target: R-TYPE-007
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
from: b287d6fd2c02
to: 4f785f93c4dc
---

## Clauses

@ C2 edit
~ A-DOC-1 MUST change only the type and tool-set fields when the type or sets change, as one undoable command; units, parameters, features and bodies stay as they [-are.-]{+are, and the process of a body that the new type would change is written down with it (R-FAB-001.C4).+}
@ V1 edit
~ The document text before and after a change of type differs only in the type and tool-set [-fields.-]{+fields and in the processes that bodies keep.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,2 +10,2 @@
 **When** the type is changed to `print3d` and Motion is added; then Undo runs.
-**Then** the document text differs from the original only in the type and tool-set fields, and is identical after Undo.
+**Then** the document text differs from the original only in the type and tool-set fields and in the process `cut` that its bodies keep, and is identical after Undo.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The type and tool sets can be changed at any time from the type chip or Project ▸ Tool sets. Only those two fields of the project change, and the change can be undone. Units, parameters, features and bodies stay as they are, so a woodworking project switched to 3D print keeps its inches. The toolbar, shelves and tabs follow at once. "Show all tools" lists every tool, grouped by craft, and marks those that cannot use the current selection. Turning a tool set off hides its tools, but what was made with them stays and can still be edited.
+**Requirement.** The type and tool sets can be changed at any time from the type chip or Project ▸ Tool sets. Only those two fields of the project change, and the change can be undone. So that each body is still made as before, the process of a body that the new type would change is written into the project; the Print tab therefore stays while a body is printed. Units, parameters, features and bodies stay as they are, so a woodworking project switched to 3D print keeps its inches. The toolbar, shelves and tabs follow at once. "Show all tools" lists every tool, grouped by craft, and marks those that cannot use the current selection. Turning a tool set off hides its tools, but what was made with them stays and can still be edited.
 
```
