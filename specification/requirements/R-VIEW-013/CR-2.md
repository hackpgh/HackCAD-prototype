---
id: R-VIEW-013.CR-2
target: R-VIEW-013
kind: revision
version: 0.9.0
date: 2026-12-15
issue: "#163"
summary: "view buttons as one row of icons under the corner widget, with tooltips (SRC-35, #163)"
from: 8fc4c3bd5553
to: be9612466c8b
---

## Clauses

@ C1 edit
~ A-UI-1 MUST show checkable "Pan" and "Orbit" buttons [-side by side -]in the [-viewport's-]{+icon+} [-upper-right-]{+row+} [-column,-]{+of+} [-below the corner widget and its switch when there is one and above the projection button,-]{+R-VIEW-015,+} with at most one of them on.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,2 +10,2 @@
 **When** "Pan" is clicked and the left button is dragged from a corner by 50 px; then "Orbit" is clicked and the left button is dragged by 50 px; then the left button is clicked on another face.
-**Then** "Pan" is checked, the cursor is an open hand, then a closed hand during the drag, and the corner stays under the pointer within 1 px with no turn; clicking "Orbit" unchecks "Pan", the cursor shows turning arrows and the drag turns the view with vertical edges still vertical; the buttons sit under the corner widget and above the projection button; and the top face is still the only selection, with no hover highlight during either mode.
+**Then** "Pan" is checked, the cursor is an open hand, then a closed hand during the drag, and the corner stays under the pointer within 1 px with no turn; clicking "Orbit" unchecks "Pan", the cursor shows turning arrows and the drag turns the view with vertical edges still vertical; and the top face is still the only selection, with no hover highlight during either mode.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Two buttons under the corner widget, "Pan" with a hand and "Orbit" with turning arrows, make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool, changing workspace or opening another project ends it; that Esc keeps the selection. The middle button, the wheel, the trackpad and Option + left drag still work as always.
+**Requirement.** Two of the icons under the corner widget (R-VIEW-015), a hand for "Pan" and turning arrows for "Orbit", make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool, changing workspace or opening another project ends it; that Esc keeps the selection. The middle button, the wheel, the trackpad and Option + left drag still work as always.
 
```
