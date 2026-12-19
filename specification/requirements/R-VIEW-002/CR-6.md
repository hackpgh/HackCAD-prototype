---
id: R-VIEW-002.CR-6
target: R-VIEW-002
kind: revision
version: 0.18.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038 C6 TC-2); polygon keeps sides and width (R-SKT-052); fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways two-finger drag and wheel pan, hint (R-VIEW-002 C3 C10 C12 C13 C16-C18, TC-2 TC-5 TC-6 TC-8 TC-9); Shift+drag box, provisional (R-VIEW-003 C6 TC-3, R-SKT-047 C8 TC-9)"
from: bb670b37a833
to: 25a8944f89c5
---

## Clauses

@ meta.source
- [F-VIEW-1.AC1, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.C1, F-VIEW-1.C2, F-VIEW-1.C6, F-VIEW-1.C7, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-34]
+ [SRC-41, F-VIEW-1.AC16, F-VIEW-1.C11, F-VIEW-1.AC1, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.C1, F-VIEW-1.C2, F-VIEW-1.C6, F-VIEW-1.C7, SRC-15#p18, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-34]
@ meta.constrained_by
- [A-REND-1, A-UI-1]
+ [A-REND-1, A-UI-1, A-HELP-1]
@ meta.design
- [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4, SCR-SHELL-06.I8, SCR-SHELL-06.I9, DLG-SHELL-03.E2]
+ [SCR-SHELL-06.E1, SCR-SHELL-06.E2, SCR-SHELL-06.S3, SCR-SHELL-06.I2, SCR-SHELL-06.I3, SCR-SHELL-06.I4, SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I16, DLG-SHELL-03.E2]
@ C3 edit
~ A-UI-1 MUST, on a trackpad and in both styles, zoom at the pointer with a two-finger drag and no [-modifier,-]{+modifier that begins mostly up or down, pan with one that begins mostly sideways (C17),+} orbit with Option (Alt on Windows and Linux) and a two-finger drag, pan with Control and a two-finger drag, and zoom at the pointer with a pinch.
@ C10 edit
~ A-UI-1 MUST, with a mouse wheel and in both styles,{+ zoom at the pointer on a notch up or down and pan sideways by a tenth of the viewport's width on a sideways notch with no modifier,+} turn the view about the vertical by 15° per notch while Option (Alt) is held and move it by a tenth of the viewport's height per notch while Control is held, taking the turn from whichever axis of the wheel moved and the move along the axis that moved, each in the direction that the same two-finger drag has.
@ C12 edit
~ A-UI-1 MUST [-treat-]{+pan with+} a left drag [-with-]{+while+} Option (Alt) [-held-]{+is+} [-as a middle-button drag, Shift included,-]{+held,+} in both styles, {+keeping the point under the pointer under it, +}and{+ treat+} a left click with Option (Alt) held that moves less than the drag distance as a plain left click.
@ C13 edit
~ A-UI-1 MUST list on the Navigation page of [-Settings-]{+Settings, under "Mouse and trackpad",+} what {+a left drag, an Option (Alt) left drag, a Shift left drag, +}scrolling{+ up and down and sideways+} with no modifier,{+ scrolling+} with Option (Alt) and with Control, {+and +}a pinch[- and an Option (Alt) left drag-] do, and on macOS the line about macOS Zoom taking Control with scrolling first.
@ C16 insert after C15
+ A-UI-1 MUST orbit as C1 and C4 say, in both styles, with a left drag and no modifier that moves more than the drag distance, wherever it starts in the 3D view, except where the press is taken first by the corner widget, the icon row, a tool's handle or, in an open sketch, a shape that the drag moves.
@ C17 insert after C16
+ A-UI-1 MUST decide whether a two-finger drag with no modifier zooms or pans by its first movement, zooming when it is more up or down than sideways and panning otherwise, and keep that choice as C14 says; while it pans it MUST follow both directions of the fingers, keeping the point under the pointer under it.
@ C18 insert after C17
+ A-HELP-1 MUST say in the hint bar, in the Model workspace with nothing selected and no tool on, "Click to select · Drag to turn the view · Option + drag to move it · Shift + drag for a box", with Alt on Windows and Linux.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** a 100 mm box with one corner under the pointer.
-**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then, in each style, two-finger scroll events (with a scroll phase and a pixel delta) are sent with no modifier, with Option (Alt), and with Control, and a pinch is sent.
-**Then** in the default style the first turns the view with the corner fixed on screen within 1 px, also when the press is just outside the corner or an edge, and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; in both styles the plain two-finger drag and the pinch zoom with the corner under the pointer within 1 px, the Option (Alt) drag orbits with vertical edges still vertical, and the Control drag pans without turning or zooming.
+**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then, in each style, two-finger scroll events (with a scroll phase and a pixel delta) are sent up and down with no modifier, with Option (Alt), and with Control, and a pinch is sent.
+**Then** in the default style the first turns the view with the corner fixed on screen within 1 px, also when the press is just outside the corner or an edge, and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; in both styles the plain up-and-down two-finger drag and the pinch zoom with the corner under the pointer within 1 px, the Option (Alt) drag orbits with vertical edges still vertical, and the Control drag pans without turning or zooming.
--- a/TC-5.md
+++ b/TC-5.md
@@ -9,3 +9,3 @@
 **Given** the 100 mm box in front view, in SketchUp style and then in Fusion style.
-**When** one wheel notch is sent with Option (Alt), once on the vertical axis and once on the horizontal axis; one notch with Control; a left drag with Option (Alt); the same with Shift as well; and a left click with Option (Alt) on a face that moves 1 px.
-**Then** each Option (Alt) notch turns the view by 15° ± 0.01° about the vertical, whichever axis carried it, with vertical edges still vertical; the Control notch moves the view by a tenth of the viewport's height ± 1 px without turning or zooming; the Option (Alt) drag orbits in SketchUp style and pans in Fusion style, and with Shift does the other; the Option (Alt) click selects the face and moves no camera; and on macOS the test sends the modifiers as Qt::AltModifier and Qt::MetaModifier, elsewhere as Qt::AltModifier and Qt::ControlModifier.
+**When** one wheel notch is sent with no modifier on the vertical axis and one on the horizontal axis; one with Option (Alt), once on the vertical axis and once on the horizontal axis; one notch with Control; a left drag with Option (Alt); and a left click with Option (Alt) on a face that moves 1 px.
+**Then** the plain vertical notch zooms at the pointer and the plain horizontal one moves the view sideways by a tenth of the viewport's width ± 1 px without turning or zooming; each Option (Alt) notch turns the view by 15° ± 0.01° about the vertical, whichever axis carried it, with vertical edges still vertical; the Control notch moves the view by a tenth of the viewport's height ± 1 px without turning or zooming; the Option (Alt) drag pans in both styles with the corner under the pointer within 1 px and no turn; the Option (Alt) click selects the face and moves no camera; and on macOS the test sends the modifiers as Qt::AltModifier and Qt::MetaModifier, elsewhere as Qt::AltModifier and Qt::ControlModifier.
--- a/TC-6.md
+++ b/TC-6.md
@@ -10,2 +10,2 @@
 **When** the page is read in SketchUp style and in Fusion style.
-**Then** it lists scrolling with no modifier as zoom, with Option (Alt) as orbit, with Control as pan, the pinch as zoom, and the Option (Alt) left drag as the middle button, the same in both styles; and on macOS it shows the line about macOS Zoom and Control with scrolling, which is absent on Windows and Linux.
+**Then** under "Mouse and trackpad" it lists the left drag as orbit, the Option (Alt) left drag as pan, the Shift left drag as select with a box, scrolling up and down as zoom, scrolling sideways as pan, scrolling with Option (Alt) as orbit, with Control as pan, and the pinch as zoom, the same in both styles; and on macOS it shows the line about macOS Zoom and Control with scrolling, which is absent on Windows and Linux.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: A sideways two-finger drag pans
+verifies: [C3, C17]
+---
+
+Qt Test, shell.
+
+**Given** a 100 mm box with one corner under the pointer, in front view, in SketchUp style and then in Fusion style.
+
+**When** a two-finger gesture is sent (scroll phases begin, update, end, then momentum) whose first update is 20 px sideways and 5 px up, followed by updates of 10 px up and 10 px sideways and momentum; then one whose first update is 20 px up and 5 px sideways, followed by sideways updates.
+
+**Then** the first gesture pans the view the whole way, following both directions, with no zoom and no turn, the corner moving with the fingers within 1 px; the second zooms the whole way with the corner under the pointer within 1 px and does not pan.
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: A plain drag orbits, wherever it starts
+verifies: [C16, C18]
+---
+
+Qt Test, shell.
+
+**Given** a 100 mm box in the Model workspace, nothing selected, no tool on, in SketchUp style and then in Fusion style; then the same box with a sketch open on its top face holding a line.
+
+**When** the hint bar is read; a left drag of 50 px is made from empty space and one from a face of the box; a left press is moved 1 px and released on the face; in the open sketch a left drag is made from empty space and one from the line; a left drag is made from the view cube.
+
+**Then** the hint bar says "Click to select · Drag to turn the view · Option + drag to move it · Shift + drag for a box" (Alt on Windows and Linux); both drags in the Model workspace orbit about the point of C4 with vertical edges still vertical, in both styles, and select nothing; the short press selects the face; in the sketch the drag from empty space orbits and the drag from the line moves the line and not the camera; the drag on the cube does what the cube does.
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,4 @@
 
+**Drag to orbit (SRC-41).** After testing, a plain left drag orbits, Option (Alt) + left drag pans, and the selection box moves to Shift + left drag (R-VIEW-003.C6); on a trackpad a two-finger drag that begins sideways pans, one that begins up or down zooms, and a mouse wheel's sideways notch pans. Option + left drag no longer copies the middle button: it pans in both styles, so Option + Shift + drag has no meaning of its own. The box gesture is provisional: the developer will decide again with testers' feedback.
+
 **Rationale.** Members arrive from both SketchUp and Fusion, and navigation is the first thing that feels wrong. Scrolling means zooming in nearly every application, and many laptops and mice have no middle button (SRC-34).
```
