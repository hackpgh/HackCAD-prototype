---
id: R-VIEW-001.CR-1
target: R-VIEW-001
kind: revision
version: 0.4.3
date: 2026-12-14
issue: 6
summary: "as built (#6): where Qt gives no native window to draw into, as under Wayland, the viewport shows the off-screen image (C8)"
from: e6acec33dbd1
to: fce993de44f5
---

## Clauses

@ C8 insert after C7
+ A-UI-1 MUST show the off-screen image of C7 in the viewport where Qt gives no native window to draw into, as under Wayland and in tests without a display.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Without a native window
+verifies: [C8]
+---
+
+Qt Test, shell.
+
+**Given** the box in a window of Qt's `offscreen` platform, which has no native windows.
+**When** the window is painted.
+**Then** left of the view controls, the viewport shows exactly the off-screen image of the scene.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The 3D view is drawn by one WebGPU renderer (Dawn) inside the Qt window, using Metal, Direct3D 12 or Vulkan depending on the system. It draws shaded triangles and edge lines from the meshes the core supplies and never touches exact geometry. A changed body appears within 0.1 seconds of the core reporting it. Window size and screen scale are followed, so everything stays sharp. If the graphics device is lost, for example after a driver update or sleep, it is created again and nothing is lost. If the computer has no suitable graphics device, a message says so, and the project can still be saved. The same scene can also be drawn into an image, which tests, step pictures and thumbnails use.
+
+On Linux the renderer draws into X11 windows. Under Wayland, where drawing into Qt's window is not built yet, the view shows the off-screen image instead: the same picture, with the extra work of copying it.
 
```
