---
id: R-VIEW-002.CR-7
target: R-VIEW-002
kind: revision
version: 0.19.0
date: 2026-12-19
issue: "#271"
summary: "SRC-42 (#271): choosing a step ends the first framing of the whole model (C9, TC-4), as the view now follows the chosen step (R-VIEW-017)"
from: 25a8944f89c5
to: cf1f19fada81
---

## Clauses

@ meta.source
- [SRC-41, F-VIEW-1.AC16, F-VIEW-1.C11, F-VIEW-1.AC1, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.C1, F-VIEW-1.C2, F-VIEW-1.C6, F-VIEW-1.C7, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-34]
+ [SRC-42, SRC-41, F-VIEW-1.AC16, F-VIEW-1.C11, F-VIEW-1.AC1, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.C1, F-VIEW-1.C2, F-VIEW-1.C6, F-VIEW-1.C7, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-34]
@ C9 edit
~ A-UI-1 MUST keep the whole model framed while it changes and the window is resized, until the member moves the camera {+or chooses a step (R-VIEW-017 C1) +}for the first time in that project.

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -9,3 +9,3 @@
 **Given** a new project in which a block 40 mm wide was made.
-**When** its width changes to 400 mm; then the wheel is turned; then the width changes back.
-**Then** after the first change the view shows more than three times the height it did, so that the block fits; after the last the camera has not moved.
+**When** its width changes to 400 mm; then the wheel is turned; then the width changes back. In a second new project with the same block, a step is chosen in the history bar, and the width then changes to 400 mm.
+**Then** after the first change the view shows more than three times the height it did, so that the block fits; after the last the camera has not moved. In the second project, after the step was chosen the camera moves only as R-VIEW-017 says, and the change of width does not frame the whole model again.
--- a/prose.md
+++ b/prose.md
@@ -13 +13,3 @@
 **Verification.** Qt Test with simulated input, reading the camera.
+
+**Choosing a step ends the first framing (SRC-42).** A new project keeps its whole model framed until the member moves the camera; choosing a step now ends it too, because from then on the view follows the chosen step (R-VIEW-017) and must not jump back to the whole model at the next rebuild.
```
