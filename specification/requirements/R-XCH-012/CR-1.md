---
id: R-XCH-012.CR-1
target: R-XCH-012
kind: correction
version: 0.20.15
date: 2026-12-22
issue: "#71"
summary: "as built (#71): ends at most 1 mm apart are a gap, further apart a line on purpose; left-out contours are not counted; kerf moves only closed Cut contours, corners rounded; overlaps and crossings are named but do not stop the export"
from: 20e615820d3e
to: 2b29ffb86c56
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **Verification.** GoogleTest on prepared outlines, Qt Test on the sheet.
+
+**As built (#71).** Open ends at most 1 mm apart are reported as a gap; ends further apart are taken as a line drawn so on purpose and are not a gap, and each end is paired with its nearest. Left-out contours are not counted, checked or written. Kerf moves only closed contours set to Cut; their corners are rounded with the kerf, as the beam cuts them. The narrowest place of a contour that vanishes or crosses itself is named, such as "Hole 1: the 0.15 mm slot is narrower than the cut." Contours that lie on each other or cross are named under the list but do not stop the export (C7 reports them). Join works on a copy taken from the model; the model and the sketch stay as they are (C8), so the next export starts from the same gaps.
```
