---
id: R-VIEW-001
title: Draw the model in the window
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 1
source: [F-VIEW-1.C1, SRC-15#p18, SRC-15#p42, SRC-17#p6]
constrained_by: [A-REND-1, A-UI-1, A-API-1, ADR-4]
design: [SCR-SHELL-02.E7, SCR-SHELL-02.S8]
requires: [R-APP-003]
hash: e6acec33dbd1
---

C1: A-REND-1 MUST draw into the native window handle of the Qt viewport through Dawn, with Metal on macOS, Direct3D 12 on Windows and Vulkan on Linux.
C2: A-REND-1 MUST draw each body's triangles shaded and its edge polylines as lines, using only the meshes from A-API-1.
C3: A-REND-1 MUST replace a body's mesh when an event reports it changed, and draw the new one within 100 ms of the event.
C4: A-REND-1 MUST follow changes of window size and screen scale, so that lines and text stay sharp.
C5: A-REND-1 MUST recover when the graphics device is lost by creating it again, without losing the document.
C6: A-UI-1 MUST show a message with the reason, and keep menus and saving usable, when no suitable graphics device exists.
C7: A-REND-1 MUST be able to draw the same scene off-screen into an image.
V1: A 40 × 20 × 10 mm box shows as a shaded solid with 12 edges on all three systems.
<!-- file: TC-1.md -->
---
id: TC-1
title: A box on three systems
verifies: [C1, C2, C7]
---

Qt Test, shell, in CI on macOS, Windows and Linux (software device where there is no GPU).

**Given** a 40 × 20 × 10 mm box in the isometric view.
**When** the window is captured and the same scene is drawn off-screen at the same size.
**Then** the renderer reports Metal, Direct3D 12 and Vulkan respectively; three faces with three different shades and nine visible edges are found; and the two images differ in at most 0.5 % of the pixels.
<!-- file: TC-2.md -->
---
id: TC-2
title: Changes and resizing
verifies: [C3, C4]
---

Qt Test, shell.

**Given** the box.
**When** its height changes to 20 mm; then the window is resized from 1280 × 800 to 1920 × 1080; then the screen scale is set to 200 %.
**Then** the new shape is drawn within 100 ms of the event; the drawing surface matches the viewport's pixel size each time; and a circle has equal width and height within 1 px.
<!-- file: TC-3.md -->
---
id: TC-3
title: Device lost or missing
verifies: [C5, C6]
---

Qt Test, shell, with a renderer that can be told to lose its device or to find none.

**Given** a project with unsaved changes.
**When** the device is lost; and, in a second run, none is found at start.
**Then** in the first run the model is drawn again within 2 s with the same camera; in the second "HackCAD can't use this computer's graphics" shows with a reason, and Ctrl/Cmd+S saves.
<!-- file: prose.md -->
**Requirement.** The 3D view is drawn by one WebGPU renderer (Dawn) inside the Qt window, using Metal, Direct3D 12 or Vulkan depending on the system. It draws shaded triangles and edge lines from the meshes the core supplies and never touches exact geometry. A changed body appears within 0.1 seconds of the core reporting it. Window size and screen scale are followed, so everything stays sharp. If the graphics device is lost, for example after a driver update or sleep, it is created again and nothing is lost. If the computer has no suitable graphics device, a message says so, and the project can still be saved. The same scene can also be drawn into an image, which tests, step pictures and thumbnails use.

**Rationale.** One renderer for every system and later shell (SRC-15#p44).

**Verification.** Image checks on the three systems in CI.
