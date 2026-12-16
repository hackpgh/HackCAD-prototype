---
id: A-UI-1.CR-2
target: A-UI-1
kind: correction
version: 0.10.2
date: 2026-12-15
issue: "#169"
summary: "as built (#169): what works in the 3D view is a layer of it, asked in one fixed order"
from: 7f3931ef9116
to: 36bd186faf17
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). Its mouse and key handling is shared by several helper objects that watch the view, such as the sketch tools, the sketch edits, the camera keys and the corner; the queued refactors change how they are attached, not what they do. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet.
+**As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). What works in it on top of the camera, so far the open sketch, its selecting, its drawing tools and its edits, is a layer of the view: the view asks its layers in one fixed order about a press, a key and a click, draws them in the opposite order, and does itself what none of them takes. A press belongs to the layer that took it until the button is up, and a layer that is deleted is taken off the view. The corner and the camera keys belong to the view itself. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet.
```
