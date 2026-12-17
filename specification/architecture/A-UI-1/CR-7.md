---
id: A-UI-1.CR-7
target: A-UI-1
kind: correction
version: 0.10.22
date: 2026-12-16
issue: "#182"
summary: "as built (#182): the workspace frame's top row, type button and library rail are classes of their own, the default hint and properties are the last mode, and the floating fields share one base"
from: 4df1cf217a55
to: 39bc39c7d402
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,5 +6,5 @@
 
-**As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). What works in it on top of the camera, so far the open sketch, its selecting, its drawing tools and its edits, is a layer of the view: the view asks its layers in one fixed order about a press, a key and a click, draws them in the opposite order, and does itself what none of them takes. A press belongs to the layer that took it until the button is up, and a layer that is deleted is taken off the view. The corner and the camera keys belong to the view itself. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet.
+**As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). What works in it on top of the camera, so far the open sketch, its selecting, its drawing tools and its edits, is a layer of the view: the view asks its layers in one fixed order about a press, a key and a click, draws them in the opposite order, and does itself what none of them takes. A press belongs to the layer that took it until the button is up, and a layer that is deleted is taken off the view. The corner and the camera keys belong to the view itself. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet. The workspace frame arranges the regions; its top row is built from parts of their own: the workspace tabs with the camera place kept per workspace (`workspace_tabs.*`), the project type button with its menu (`type_chip.*`), and the library rail (`library_rail.*`). The fields that float over the view, the one beside a drawn shape and the one of a size, share one base (`floating_card.h`).
 
-What a feature adds to the window is a mode: one class that answers what the hint bar and the properties panel say while it works, which bar it brings, what Esc does for it and what it adds to the search and the menus, and one line where the window builds its modes. The window and its frame ask whichever modes are registered, and a mode that goes away takes itself off the window, so a new feature changes none of the window's own code.
+What a feature adds to the window is a mode: one class that answers what the hint bar and the properties panel say while it works, which bar it brings, what Esc does for it and what it adds to the search and the menus, and one line where the window builds its modes. The window and its frame ask whichever modes are registered, and a mode that goes away takes itself off the window, so a new feature changes none of the window's own code. What the hint bar and the properties panel say when no other mode has a say, the active tool, the hints of selecting and the names of what is selected, is itself a mode (`model_selection_mode.*`), the last in the list whatever joins later, so the frame only asks and shows.
 
```
