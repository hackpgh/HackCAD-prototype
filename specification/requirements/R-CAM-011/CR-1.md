---
id: R-CAM-011.CR-1
target: R-CAM-011
kind: correction
version: pending
date: 2026-12-30
issue: "#92"
summary: "as built (#92): one operation for each step of the history, an outline that waits for the other side, the published or typed depth of a pass, own offsets in place of Clipper2, fewer tabs where four do not fit, and the controls of the panel and the setup list"
from: 246949b8dfe5
to: 85373dc8f072
---

## Clauses

@ C2 edit
~ A-CAM-1 MUST add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of [-corners.-]{+corners; at most half of the stock's thickness high, and fewer where four do not find room.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The toolpath engine must cut outside the line for an outer outline and inside for an opening, offset by the tool's radius, with no more than 0.02 mm cut into the part.
-- The toolpath engine must add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners.
+- The toolpath engine must add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners; at most half of the stock's thickness high, and fewer where four do not find room.
 - The toolpath engine must lift the tool over each tab so that its full width and height remain, measured after the tool's radius has been taken into account.
@@ -11,2 +11,4 @@
 
+**As built (#92).** The warning about missing tabs stands on the operation. The setup sheet is not built yet; it takes the warning from the same data.
+
 **Verification.** GoogleTest measures the remaining stock after the cut. After the outline the part is joined to the blank by four tabs of the stated size.
```
