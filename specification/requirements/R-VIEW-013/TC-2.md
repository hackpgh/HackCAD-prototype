---
id: TC-2
title: Ending the mode and other input
verifies: [C6, C7, C8, C9]
---

Qt Test, shell.

**Given** the box with its top face selected and "Pan" on.
**When** the hint bar is read; the wheel is turned and the middle button dragged; then Esc is pressed; then "Orbit" is turned on, guided mode is turned off and on, and Sketch is started; then "Pan" is turned on and clicked again; then "Pan" is turned on and the workspace changes to Assembly and back; then "Orbit" is turned on and another project is made.
**Then** the hint bar says "Drag to pan · Esc to stop", and "Drag to orbit · Esc to stop" without guided mode too; the wheel zooms and the middle button orbits; Esc turns "Pan" off and the top face stays selected; starting Sketch turns "Orbit" off; the second click turns "Pan" off; the change of workspace turns it off, and so does the other project; and the accessible names are "Pan" and "Orbit", with the checked state announced, reached by Tab after the corner widget.
