---
id: R-VIEW-001
title: Draw the model in the window
status: active
version: 0.4.3
rev: 1
page: REQ.VIEW
slot: reqs
order: 1
source: [F-VIEW-1.C1, SRC-15#p18, SRC-15#p42, SRC-17#p6]
constrained_by: [A-REND-1, A-UI-1, A-API-1, ADR-4]
design: [SCR-SHELL-02.E7, SCR-SHELL-02.S8]
requires: [R-APP-003]
hash: fce993de44f5
refs: [A-API-1, A-REND-1, A-UI-1]
pins: [specification@0.10.28]
---

C1: A-REND-1 MUST draw into the native window handle of the Qt viewport through Dawn, with Metal on macOS, Direct3D 12 on Windows and Vulkan on Linux.
C2: A-REND-1 MUST draw each body's triangles shaded and its edge polylines as lines, using only the meshes from A-API-1.
C3: A-REND-1 MUST replace a body's mesh when an event reports it changed, and draw the new one within 100 ms of the event.
C4: A-REND-1 MUST follow changes of window size and screen scale, so that lines and text stay sharp.
C5: A-REND-1 MUST recover when the graphics device is lost by creating it again, without losing the document.
C6: A-UI-1 MUST show a message with the reason, and keep menus and saving usable, when no suitable graphics device exists.
C7: A-REND-1 MUST be able to draw the same scene off-screen into an image.
C8: A-UI-1 MUST show the off-screen image of C7 in the viewport where Qt gives no native window to draw into, as under Wayland and in tests without a display.
V1: A 40 × 20 × 10 mm box shows as a shaded solid with 12 edges on all three systems.
