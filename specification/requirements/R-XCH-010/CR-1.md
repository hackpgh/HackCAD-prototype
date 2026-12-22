---
id: R-XCH-010.CR-1
target: R-XCH-010
kind: correction
version: 0.20.15
date: 2026-12-22
issue: "#71"
summary: "as built (#71): faces and sketches export, drawing sheets not yet; layers carry the nearest AutoCAD colour and the exact true colour and the line weight; the origin is the lower left of all exported contours after the kerf; Polylines replaces only splines and ellipses"
from: c8119fc2fb76
to: 6d118c19f338
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** GoogleTest, and an independent DXF reader in CI.
+
+**As built (#71).** A face of a body or a sketch is exported; a drawing sheet cannot be yet (C1). The 2000 form carries the tables, block records and objects that AutoCAD 2000 readers expect, with handles, but no paper-space layouts. Each layer has the nearest AutoCAD colour number and the profile's exact colour as a true colour, and the profile's line width as its line weight. The lower left corner at the origin (C6) is that of all exported contours together, after the kerf. A sketch's points, construction lines and projected references are left out; text is not built in sketches yet, so no text is written. Polylines (C4, "when chosen") are the "Polylines" box of DLG-EXPORT-02; they replace only splines and ellipses, while lines, arcs and circles stay what they are.
```
