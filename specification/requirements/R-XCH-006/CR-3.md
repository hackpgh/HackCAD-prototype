---
id: R-XCH-006.CR-3
target: R-XCH-006
kind: correction
version: pending
date: 2027-01-01
issue: "#117"
summary: "as built (#117): a STEP file whose inch or degree unit names no dimensions, as files of connector makers do, is read instead of refused as damaged"
from: a57879029a4c
to: 5c8a6745da98
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -11 +11,5 @@
 **Then** the block measures 25.4 × 50.8 × 76.2 mm; the volume drops by 498.7 mm³ within 0.1; the reopened project has the same volume; and after the two undos the document equals the empty one.
+
+**Given** the same block in a file whose inch and degree units name no dimensions (`NAMED_UNIT(*)`).
+**When** it is read.
+**Then** it has the same size; with no factor in the unit either, the file is refused as damaged.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** STEP files (AP203, AP214 and AP242) come in at true size, whatever units they use. An assembly becomes one part per distinct product, with names and colours, and each occurrence is placed as in the file. The import is a single step that can be undone, and new features can be built on the part; its original history is not in the file. The geometry is stored in the project, so the original file is no longer needed. A file that cannot be read changes nothing and gives the reason; if only some faces fail, their number is reported and the member decides. Reading happens in the background and can be cancelled. Small gaps are repaired; a body that stays open is marked as a surface.
+**Requirement.** STEP files (AP203, AP214 and AP242) come in at true size, whatever units they use. An inch or a degree that is written without its dimensions, as connector makers do, counts too. An assembly becomes one part per distinct product, with names and colours, and each occurrence is placed as in the file. The import is a single step that can be undone, and new features can be built on the part; its original history is not in the file. The geometry is stored in the project, so the original file is no longer needed. A file that cannot be read changes nothing and gives the reason; if only some faces fail, their number is reported and the member decides. Reading happens in the background and can be cancelled. Small gaps are repaired; a body that stays open is marked as a surface.
 
```
