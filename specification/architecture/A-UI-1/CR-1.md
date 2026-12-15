---
id: A-UI-1.CR-1
target: A-UI-1
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: 5fbc3dee0423
to: 7f3931ef9116
---

## Clauses

@ P5 insert after P4
+ provides: 3D view controls — the view cube or axis widget with the row of icon buttons under it (switch, Pan, Orbit, projection), keys and gestures for the camera, and selection by click and box
@ P6 insert after P5
+ provides: sketch drawing and editing — the sketch bar, tools, typed sizes, hint bar messages and the lost-face banner, turned into sketch commands
@ P7 insert after P6
+ provides: parameters panel and `=name` value fields, settings (theme, interface scale, units, repository of tester reports) and the report form with its token handling

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Things that belong to the operating system also live here: file dialogs, the credential store, the network connection used to send a problem report, key bindings, and display scaling. All text the user reads goes through Qt's translation system, and every control has an object name, which the acceptance scripts use to find it.
+
+**As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). Its mouse and key handling is shared by several helper objects that watch the view, such as the sketch tools, the sketch edits, the camera keys and the corner; the queued refactors change how they are attached, not what they do. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet.
```
