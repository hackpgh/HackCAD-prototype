---
id: A-UI-1.CR-3
target: A-UI-1
kind: correction
version: 0.10.5
date: 2026-12-16
issue: "#172"
summary: "as built (#172): the modes of the workspace say for themselves what the hint bar, the properties panel, the bars, Esc, the search and the menus show; the window asks them and names none"
from: 36bd186faf17
to: 12cfd0ee1470
---

## Clauses

@ P8 insert after P7
+ provides: modes of the workspace — each mode (the open sketch, the parameters panel, and those that later issues add) says for itself what the hint bar and the properties panel show, which bar it has, what Esc does for it and what it adds to the search and the menus; the window asks the registered modes and names none of them

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). What works in it on top of the camera, so far the open sketch, its selecting, its drawing tools and its edits, is a layer of the view: the view asks its layers in one fixed order about a press, a key and a click, draws them in the opposite order, and does itself what none of them takes. A press belongs to the layer that took it until the button is up, and a layer that is deleted is taken off the view. The corner and the camera keys belong to the view itself. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet.
+
+What a feature adds to the window is a mode: one class that answers what the hint bar and the properties panel say while it works, which bar it brings, what Esc does for it and what it adds to the search and the menus, and one line where the window builds its modes. The window and its frame ask whichever modes are registered, and a mode that goes away takes itself off the window, so a new feature changes none of the window's own code.
```
