---
id: R-VIEW-013.CR-1
target: R-VIEW-013
kind: revision
version: 0.8.5
date: 2026-12-15
issue: "#153"
summary: "as built (#153): the hint bar says how to stop with guided mode off too, opening another project ends the mode, and Option (Alt) with a left drag keeps working as the middle button"
from: 1fad1301d6c7
to: 8fc4c3bd5553
---

## Clauses

@ C6 edit
~ A-UI-1 MUST show "Drag to pan · Esc to stop" or "Drag to orbit · Esc to stop" in the hint bar while the matching button is [-on.-]{+on, with guided mode off too.+}
@ C7 edit
~ A-UI-1 MUST end the mode when its button is clicked again, when Esc is pressed, when a tool [-starts or-]{+starts,+} when the workspace [-changes;-]{+changes or when another project opens;+} that Esc MUST NOT clear the selection.
@ C8 edit
~ A-UI-1 MUST keep the middle button, the [-wheel and-]{+wheel,+} the trackpad gestures{+ and the left drag with Option (Alt)+} of R-VIEW-002 working while either button is on.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** the box with its top face selected and "Pan" on.
-**When** the hint bar is read; the wheel is turned and the middle button dragged; then Esc is pressed; then "Orbit" is turned on and Sketch is started; then "Pan" is turned on and clicked again; then "Pan" is turned on and the workspace changes to Assembly and back.
-**Then** the hint bar says "Drag to pan · Esc to stop"; the wheel zooms and the middle button orbits; Esc turns "Pan" off and the top face stays selected; starting Sketch turns "Orbit" off; the second click turns "Pan" off; the change of workspace turns it off; and the accessible names are "Pan" and "Orbit", with the checked state announced, reached by Tab after the corner widget.
+**When** the hint bar is read; the wheel is turned and the middle button dragged; then Esc is pressed; then "Orbit" is turned on, guided mode is turned off and on, and Sketch is started; then "Pan" is turned on and clicked again; then "Pan" is turned on and the workspace changes to Assembly and back; then "Orbit" is turned on and another project is made.
+**Then** the hint bar says "Drag to pan · Esc to stop", and "Drag to orbit · Esc to stop" without guided mode too; the wheel zooms and the middle button orbits; Esc turns "Pan" off and the top face stays selected; starting Sketch turns "Orbit" off; the second click turns "Pan" off; the change of workspace turns it off, and so does the other project; and the accessible names are "Pan" and "Orbit", with the checked state announced, reached by Tab after the corner widget.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Two buttons under the corner widget, "Pan" with a hand and "Orbit" with turning arrows, make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool or changing workspace ends it; that Esc keeps the selection. The middle button, the wheel and the trackpad still work as always.
+**Requirement.** Two buttons under the corner widget, "Pan" with a hand and "Orbit" with turning arrows, make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool, changing workspace or opening another project ends it; that Esc keeps the selection. The middle button, the wheel, the trackpad and Option + left drag still work as always.
 
```
