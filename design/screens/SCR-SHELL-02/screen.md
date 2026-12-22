---
id: SCR-SHELL-02
title: Main window
status: active
version: 0.16.7
rev: 8
maturity: draft
area: SHELL
serves: [F-TYPE-3, F-TYPE-1 (E2 I4), F-TYPE-4 (E9), F-VIEW-1 (E7 E8), F-APP-1 (E13 S7), F-APP-2 (E13 S6 I6), F-HIST-1 (E11), F-LIB-1 (E6), F-FAB-1 (E5)]
satisfies: [F-TYPE-3.AC1, F-TYPE-3.AC3, F-TYPE-3.AC4]
source: [SRC-16#p2, SRC-16#p3, SRC-16#p4, SRC-16#p5, SRC-16#p6, SRC-16#p10, SRC-15#p35, SRC-34]
hash: 54f879c67209
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-EXPORT-01, DLG-SHELL-01, SCR-HELP-01, SCR-HELP-02, SCR-HELP-03, SCR-SHELL-01, SCR-SHELL-03, SCR-SHELL-04, SCR-SHELL-05, SCR-SHELL-06]
---

E1: Workspace tabs "Model", "Assembly", "Drawing", "CAM" and, by rule, "Print" | the project type and body processes | top left; the current tab is underlined and bold
E2: Project type chip, such as "3D print ▾" | the project | beside the tabs; opens a menu with the four types, "Show all tools" and "Tool sets…" (DLG-SHELL-01)
E3: Command search field "Search tools, parts, settings, help" with its shortcut | — | top centre; opens SCR-SHELL-03
E4: Context toolbar | the selection, the type profile and the tool-set switcher | below the tabs; only tools that apply, in profile order; the active tool is highlighted; detailed in SCR-SHELL-05
E5: Model tree | parts, bodies and features | left panel; each body has a process chip; drag to reorder, right-click for actions; a "Sketches" tab sits beside it
E6: Library rail | shelves of the type profile and tool sets | left, below the tree; drag an item into the viewport or onto a face
E7: Viewport | the model | centre; hover highlights, click selects, drag manipulates; dimensions are edited in place
E8: View cube, or the axis widget by the member's choice, with one row of small icon buttons under it | the camera | upper right of the viewport; detailed in SCR-SHELL-06
E9: Properties panel | the active tool or the selection | right; step card (SCR-HELP-02) above the fields; "OK" and "Cancel" always at the bottom
E10: Hint bar | the active tool and selection | bottom of the viewport; detailed in SCR-HELP-01
E11: History timeline | the features in order | below the hint bar; rollback bar; failed features red with a link to the error coach
E12: Status bar | project and selection | bottom edge; detailed in SCR-SHELL-04
E13: Menu bar "File", "Edit", "View", "Insert", "Project", "Help" | — | the system menu bar on macOS, the top of the window elsewhere; every menu item shows its shortcut
S1: state empty project: no bodies → the tree shows "No parts yet · Click a plane and press S to sketch, or drag a part from the library"; the three origin planes are visible
S2: state nothing selected: → the toolbar shows the type's starting tools; the properties panel shows "Select something to see its settings"
S3: state tool active: → its button is highlighted, its fields fill the properties panel, and its result is previewed in the viewport
S4: state narrow window: less than 1440 px wide → the left and right panels collapse to icon rails; a click on an icon opens the panel over the viewport
S5: state feature failed: → the timeline item is red with a warning triangle, the viewport keeps the last good model, and the error coach opens (SCR-HELP-03)
S6: state unsaved changes on close: → "Save changes to ‹name›?" with "Save", "Don't save" and "Cancel"
S7: state read-only file: the file cannot be written → the title shows "Read-only" and Save opens "Save as…"
S8: state graphics unavailable: no Direct3D 12, Metal or Vulkan device → the viewport shows "HackCAD can't use this computer's graphics" with the reason and "Copy details"; menus and Save still work
S9: state saving failed: the project could not be written → "Can't save: ‹reason›" and "Your changes are still here" with "Save as…" and "Cancel"
S10: state unknown project type: this computer lacks the type that a space added → a notice says "‹name› opens as ‹type›" and that the project keeps its own type; it waits for nothing
S11: state narrow top row: the tabs, the type chip and the search field do not fit side by side (wide letters at a large interface scale) → the search field becomes a magnifier icon after the type chip, which opens SCR-SHELL-03 as the field does and names the search and its shortcut in its tooltip; if the row is still too narrow, the tab names are shortened with "…" and each shortened tab shows its whole name and shortcut in its tooltip; every tab, the chip and the icon stay visible, clickable and in the focus order
I1: entry: "Create", a template, or opening a project from SCR-SHELL-01
I2: Ctrl/Cmd+1 to 5 → Model, Assembly, Drawing, CAM, Print; an absent tab's shortcut does nothing
I3: changing the tab keeps the selection, the undo history and unsaved work
I4: "Show all tools" in E2 → the toolbar shows every tool, grouped by craft, until it is turned off; it belongs to the member and not to the project, so it stays on when another project opens
I5: Ctrl/Cmd+K → SCR-SHELL-03; Ctrl/Cmd+E → DLG-EXPORT-01; F1 → help for the active tool; G → guided mode on or off
I6: Ctrl/Cmd+S saves, Ctrl/Cmd+Z undoes, Shift+Ctrl/Cmd+Z redoes
I7: dragging the edge of a side panel resizes it; the width is remembered per member
A1: focus order is toolbar, tree, viewport, properties, timeline; F6 moves to the next region and Shift+F6 back
A2: each region has a screen-reader name equal to the name in its E clause
A3: regions never move; only their contents change with the workspace
