---
id: R-VIEW-002.CR-1
target: R-VIEW-002
kind: revision
version: 0.4.3
date: 2026-12-14
issue: 6
summary: "as built (#6): a model stays framed until the member moves the camera (C9)"
from: c01f3d3c0372
to: 53b0a332cdd7
---

## Clauses

@ C9 insert after C8
+ A-UI-1 MUST keep the whole model framed while it changes and the window is resized, until the member moves the camera for the first time in that project.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Framed until moved
+verifies: [C9]
+---
+
+Qt Test, shell.
+
+**Given** a new project in which a block 40 mm wide was made.
+**When** its width changes to 400 mm; then the wheel is turned; then the width changes back.
+**Then** after the first change the view shows more than three times the height it did, so that the block fits; after the last the camera has not moved.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. On a trackpad, two fingers orbit, Shift and two fingers pan, and a pinch zooms. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model.
+**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. On a trackpad, two fingers orbit, Shift and two fingers pan, and a pinch zooms. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model. A model that the member has not looked at from elsewhere yet stays framed by itself, so a first body is always in view whatever its size.
 
```
