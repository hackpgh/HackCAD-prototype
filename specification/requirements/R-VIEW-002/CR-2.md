---
id: R-VIEW-002.CR-2
target: R-VIEW-002
kind: revision
version: 0.7.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): scroll and two-finger drag zoom, Option (Alt) orbits, Control pans (C3, C10, C11); Option (Alt) + left drag as the middle button (C12); Navigation page lists the gestures (C13); TC-2 changed, TC-5 and TC-6 added"
from: 53b0a332cdd7
to: 8a2d4ba9981e
---

## Clauses

@ meta.source
- [F-VIEW-1.AC1, F-VIEW-1.C1, F-VIEW-1.C2, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35]
+ [F-VIEW-1.AC1, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.C1, F-VIEW-1.C2, F-VIEW-1.C6, F-VIEW-1.C7, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-34]
@ meta.design
- [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4]
+ [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4, SCR-SHELL-06.I8, SCR-SHELL-06.I9, DLG-SHELL-03.E2]
@ C3 edit
~ A-UI-1 [-MUST-]{+MUST, on a trackpad and in both styles, zoom at the pointer with a two-finger drag and no modifier,+} orbit with{+ Option (Alt on Windows and Linux) and+} a two-finger drag, pan with [-Shift-]{+Control+} and a two-finger drag, and zoom {+at the pointer +}with a [-pinch on a trackpad.-]{+pinch.+}
@ C10 insert after C9
+ A-UI-1 MUST, with a mouse wheel and in both styles, turn the view about the vertical by 15° per notch while Option (Alt) is held and move it by a tenth of the viewport's height per notch while Control is held, in the direction of the wheel, taking the step from whichever axis of the wheel moved.
@ C11 insert after C10
+ A-UI-1 MUST read Option as Qt::AltModifier and the Control key as Qt::MetaModifier on macOS, and Alt as Qt::AltModifier and Ctrl as Qt::ControlModifier on Windows and Linux.
@ C12 insert after C11
+ A-UI-1 MUST treat a left drag with Option (Alt) held as a middle-button drag, Shift included, in both styles, and a left click with Option (Alt) held that moves less than the drag distance as a plain left click.
@ C13 insert after C12
+ A-UI-1 MUST list on the Navigation page of Settings what scrolling with no modifier, with Option (Alt) and with Control, a pinch and an Option (Alt) left drag do, and on macOS the line about macOS Zoom taking Control with scrolling first.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** a 100 mm box with one corner under the pointer.
-**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then the trackpad gestures are sent.
-**Then** in the default style the first turns the view with the corner fixed on screen within 1 px and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; and the gestures do the same as their mouse equivalents.
+**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then, in each style, two-finger scroll events (with a scroll phase and a pixel delta) are sent with no modifier, with Option (Alt), and with Control, and a pinch is sent.
+**Then** in the default style the first turns the view with the corner fixed on screen within 1 px and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; in both styles the plain two-finger drag and the pinch zoom with the corner under the pointer within 1 px, the Option (Alt) drag orbits with vertical edges still vertical, and the Control drag pans without turning or zooming.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: Wheel with modifiers and Option + left drag
+verifies: [C10, C11, C12]
+---
+
+Qt Test, shell.
+
+**Given** the 100 mm box in front view, in SketchUp style and then in Fusion style.
+**When** one wheel notch is sent with Option (Alt), once on the vertical axis and once on the horizontal axis; one notch with Control; a left drag with Option (Alt); the same with Shift as well; and a left click with Option (Alt) on a face that moves 1 px.
+**Then** each Option (Alt) notch turns the view by 15° ± 0.01° about the vertical, whichever axis carried it, with vertical edges still vertical; the Control notch moves the view by a tenth of the viewport's height ± 1 px without turning or zooming; the Option (Alt) drag orbits in SketchUp style and pans in Fusion style, and with Shift does the other; the Option (Alt) click selects the face and moves no camera; and on macOS the test sends the modifiers as Qt::AltModifier and Qt::MetaModifier, elsewhere as Qt::AltModifier and Qt::ControlModifier.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Navigation page lists the gestures
+verifies: [C13]
+---
+
+Qt Test, shell.
+
+**Given** the Settings dialog open on "Navigation".
+**When** the page is read in SketchUp style and in Fusion style.
+**Then** it lists scrolling with no modifier as zoom, with Option (Alt) as orbit, with Control as pan, the pinch as zoom, and the Option (Alt) left drag as the middle button, the same in both styles; and on macOS it shows the line about macOS Zoom and Control with scrolling, which is absent on Windows and Linux.
--- a/prose.md
+++ b/prose.md
@@ -1,6 +1,8 @@
-**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. On a trackpad, two fingers orbit, Shift and two fingers pan, and a pinch zooms. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model. A model that the member has not looked at from elsewhere yet stays framed by itself, so a first body is always in view whatever its size.
+**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. Scrolling zooms in both styles, on a wheel and on a trackpad alike: holding Option (Alt on Windows and Linux) turns scrolling into orbiting, and holding Control turns it into panning; a pinch zooms. A wheel notch with Option turns the view by 15° about the vertical, and with Control moves it by a tenth of the viewport's height. A left drag with Option behaves exactly like the middle button, so a trackpad or a two-button mouse can do everything. Settings › Navigation lists all of this. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model. A model that the member has not looked at from elsewhere yet stays framed by itself, so a first body is always in view whatever its size.
 
-Assumed: SketchUp style as the default (the UX design leaves this open, SRC-16#p35); the order of keys 5 to 7; the trackpad gestures; and the 0.3 seconds. Support for a 3D mouse is also an open question and is not included.
+Qt on macOS reports the Command key as Control and the Control key as Meta, so C11 names the modifiers Qt reports. Windows and Linux turn Alt + wheel into a sideways step, which is why C10 takes the step from either axis. macOS turns Shift + wheel sideways too, which the zoom already allows for.
 
-**Rationale.** Members arrive from both SketchUp and Fusion, and navigation is the first thing that feels wrong.
+Assumed: SketchUp style as the default (the UX design leaves this open, SRC-16#p35); the order of keys 5 to 7; the 0.3 seconds; 15° and a tenth of the height per wheel notch. The scroll mapping is the developer's (SRC-34). Support for a 3D mouse is also an open question and is not included.
+
+**Rationale.** Members arrive from both SketchUp and Fusion, and navigation is the first thing that feels wrong. Scrolling means zooming in nearly every application, and many laptops and mice have no middle button (SRC-34).
 
```
