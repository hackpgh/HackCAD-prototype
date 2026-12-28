---
id: R-FAB-003.CR-3
target: R-FAB-003
kind: correction
version: pending
date: 2026-12-28
issue: "#82"
summary: "as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first"
from: 89537c73a654
to: 4d241b45b4d5
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a project `mill-stand` with 12 cut bodies, 1 laser body from 1/8 in acrylic, 3 print bodies, a ref body, bought parts and a wiring list, with stand-ins for the exporters that do not exist yet,
+**Given** a project `mill-stand` with 12 cut bodies, 1 laser body from 1/8 in acrylic, 3 print bodies, a ref body, bought parts and a wiring list, with stand-ins for the exporters of cut and electronics,
 **when** exported by process into an empty folder,
--- a/prose.md
+++ b/prose.md
@@ -2,4 +2,4 @@
 
-**Rationale.** The example is the mill stand (SRC-23#p17): Cut, Laser, Print and Electronics in a folder `mill-stand`. The files for cast and CNC groups are not in that example and are assumed; G-code comes from the CAM workspace. Each format is written by its own exporter, so a group is listed as "nothing to write yet" until its exporter exists: today laser, print and cnc are written; the cut list, the plans, the pattern for castings and the wiring list come with their own requirements. The gap of 5 mm and the name without a stock are assumed.
+**Rationale.** The example is the mill stand (SRC-23#p17): Cut, Laser, Print and Electronics in a folder `mill-stand`. The files for cast and CNC groups are not in that example and are assumed; G-code comes from the CAM workspace. Each format is written by its own exporter, so a group is listed as "nothing to write yet" until its exporter exists: today cut (the cut list and the plans, which have the paper, the sheets and the order that the project keeps), laser, print and cnc are written; the pattern for castings and the wiring list come with their own requirements. The gap of 5 mm and the name without a stock are assumed.
 
-**Verification.** GoogleTest on the folder; Qt Test on the list. Exporters that are not built yet (cut list, plans, wiring list) are replaced by stand-ins that write a marked file.
+**Verification.** GoogleTest on the folder; Qt Test on the list. Exporters that are not built yet (the wiring list, the pattern for castings) are replaced by stand-ins that write a marked file.
```
