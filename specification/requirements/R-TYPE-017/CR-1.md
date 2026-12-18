---
id: R-TYPE-017.CR-1
target: R-TYPE-017
kind: revision
version: 0.14.0
date: 2026-12-18
issue: "#243"
summary: "SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths) as well as 3D print; not common to every type; Shell stays with 3D print"
from: db4fb12a4aab
to: ebb3d11938fc
---

## Clauses

@ meta.source
- [F-TYPE-1.C6, F-TYPE-1.AC6, F-TYPE-1.C4, SRC-38]
+ [F-TYPE-1.C6, F-TYPE-1.AC6, F-TYPE-1.C4, F-TYPE-1.N1, SRC-38, SRC-39]
@ C2 edit
~ A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, `joinery`, `arrange`, [-`exploded_view`;-]{+`exploded_view`, `text`;+} print3d `split`, `shell`, `fits`, `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining `hole_wizard`, `thread`, `pocket`, `chamfer`, `tolerance`.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-**Notes for the builder.** The list lives in the data beside the profiles (for example a `common` key of `tool_sets.json`, or its own file); the profiles drop those IDs. `ToolRegister::tools()` puts the common list before the type's own tools; `groups()` puts it first in All crafts. Tools no issue has built yet (Fillet and chamfer #40, Hole #42, Pattern #43, Combine, Measure #144) stay on the toolbar, greyed, saying they come in a later version (R-TYPE-006). Shell and Text stay with 3D print; Chamfer stays with Machining beside the common Fillet and chamfer.
+**Notes for the builder.** The list lives in the data beside the profiles (for example a `common` key of `tool_sets.json`, or its own file); the profiles drop those IDs. `ToolRegister::tools()` puts the common list before the type's own tools; `groups()` puts it first in All crafts. Tools no issue has built yet (Fillet and chamfer #40, Hole #42, Pattern #43, Combine, Measure #144) stay on the toolbar, greyed, saying they come in a later version (R-TYPE-006). Text belongs to Woodworking, for CNC toolpaths, as well as to 3D print, and is not common to every type; Shell stays with 3D print only (SRC-39). The Text tool is built by #80 (R-SKT-042); until then it shows greyed on the toolbar of both types, saying it comes in a later version (R-TYPE-006), like the other tools not built. Chamfer stays with Machining beside the common Fillet and chamfer.
 
```
