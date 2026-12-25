---
id: R-VIEW-003.CR-3
target: R-VIEW-003
kind: revision
version: pending
date: 2026-12-25
issue: 346
summary: a face is found exactly between two of its triangles too (#346, SRC-45)
from: f51b5158d55a
to: bac470f672f0
---

## Clauses

@ meta.source
- [SRC-41, F-VIEW-1.AC16, F-VIEW-1.AC2, F-VIEW-1.C3, SRC-16#p5, SRC-16#p6, SRC-16#p8]
+ [SRC-45, SRC-41, F-VIEW-1.AC16, F-VIEW-1.AC2, F-VIEW-1.C3, SRC-16#p5, SRC-16#p6, SRC-16#p8]
@ C9 insert after C8
+ A-REND-1 MUST find the face also when the pointer is exactly on a line or a corner where triangles of its mesh meet, with and without perspective.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Exactly between two triangles
+verifies: [C9]
+---
+
+Framework: GoogleTest and Qt Test.
+
+**Given** a 40 mm box seen straight from the front, the top and the right without perspective, and in the isometric view with it.
+
+**When** the pointer is put exactly on the diagonal of the face, at its middle and at ten more points, and on a corner where triangles of a face with a hole meet, with a click at each.
+
+**Then** every point lights up and selects that face, and none selects the body behind it or nothing.
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **The box moves to Shift + drag (SRC-41).** A plain left drag now orbits (R-VIEW-002.C16), so the selection box is drawn with Shift held. It replaces the selection, as the plain box did, rather than adding to it; a selected sketch is kept by a box that holds no part (R-SKT-047.C8). The developer chose to try this gesture and decide further with testers' feedback.
+
+**No gaps in a face (SRC-45).** A face is drawn as triangles. Looking straight at a face without perspective, a click exactly on the line between two of them used to select nothing. The line belongs to the face like every other point of it (C9).
```
