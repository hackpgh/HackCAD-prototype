---
title: Window and projects
---

# Window and projects

What the window shows, how a project is created, opened, saved and closed without losing work, and where an issue puts its tools and
panels. It realizes part of A-UI-1 and implements R-APP-011 and R-TYPE-003 to R-TYPE-006.

## Who does what

```mermaid
flowchart TD
  window["StartWindow<br/><small>menus, title, closing</small>"] --> start["StartScreen<br/><small>SCR-SHELL-01, no project open</small>"]
  window --> frame["WorkspaceFrame<br/><small>SCR-SHELL-02.E1 to E11</small>"]
  window --> status["StatusBar<br/><small>SCR-SHELL-04</small>"]
  window --> files["ProjectFiles<br/><small>create, open, save, close</small>"]
  start -->|"what to make, what to open"| files
  files --> project["Project<br/><small>talks to the core</small>"]
  frame --> area["PanelArea<br/><small>side panels or rails</small>"]
  frame --> bar["ToolBar<br/><small>SCR-SHELL-05</small>"]
  area --> view["Viewport, ModelTree, Timeline"]
  bar --> tools["ToolRegister<br/><small>which tool can use what</small>"]
  view <--> selection["Selection<br/><small>one for the window</small>"]
  selection --> tools
  selection --> status
```

| File in `src/shell/` | What it does |
|---|---|
| `start_window.h` | `StartWindow`: puts the others together. An issue should rarely need to change it |
| `start_screen.h`, `cards.h`, `pictures.h` | The start screen, its cards, and the pictures on them, drawn by code in the colours of the theme |
| `project_files.h` | `ProjectFiles`: everything that replaces or closes the open project, with its questions |
| `project_name.h` | Which names a project may have |
| `workspace_frame.h` | `WorkspaceFrame`: the tabs, the regions, and the shortcuts between them |
| `side_panel.h` | `PanelArea`: the panels, their widths, and the rails below 1440 px |
| `model_tree.h` | The model tree and the history timeline. Both show and change the selection |
| `tool_register.h`, `tool_bar.h` | The tools and what they can work on; the toolbar with the switcher and "More ▾" |
| `status_bar.h` | Save state, units, what is selected, one message |
| `short_label.h` | A line of text with "…" at its end or in its middle, where there is no room for all of it |

`Project::isClosed()` is true until something was created, opened or restored, and the start screen shows as long. There is always a document
in the core; an empty one stands in when no project is open.

## Work is never lost

Nothing else may call `Project::create()`, `open()` or `close()`: **go through `ProjectFiles`**, which asks first.

```mermaid
flowchart TD
  want["Close, quit, create or open"] --> unsaved{"Unsaved changes?"}
  unsaved -->|no| go["Do it"]
  unsaved -->|yes| ask["Save changes to ‹name›?"]
  ask -->|Cancel| stay["The project stays open"]
  ask -->|"Don't save"| go
  ask -->|Save| save["Save"]
  save -->|worked| go
  save -->|failed| why["Can't save: ‹reason›"]
  why -->|"Save as…"| place["Choose a place"] --> save
  why -->|Cancel| stay
  go -->|"the other file cannot be opened"| stay
```

- **The recovery data outlasts every question.** The core deletes it only after a successful save or when the project is really replaced or
  closed, so a crash during a question loses nothing. The same holds for a restored project, which counts as unsaved.
- **"Don't save" is for the case that the other file opens.** When it does not, the old project is still there with its changes.
- Save asks for a place when the project has no file or the file is read-only.
- The app adds `.hackcad` to a name. If such a file exists, it asks again, because the system's dialog asked about the other name.
- While one question is open, another attempt to close does nothing.
- A file from a newer HackCAD and a project type that this computer lacks have their own messages (SCR-SHELL-01.S6, SCR-SHELL-02.S10).

A project without a file keeps its name in the core and in the recovery data. Once it has a file, the file's name is the project's.

## Regions and workspaces

There is one set of regions and one 3D view. A workspace changes what is in them, never where they are. Each workspace remembers its
camera, and the selection and the undo list belong to the project, so a change of tab cannot lose them. An active tool ends as with Esc.

From 1440 px the panels are beside the view; their edges can be dragged and the widths are remembered. Below that, rails with icons remain, and a
panel opens over the view. It has a window of its own then, because the [3D view](viewport.md) would cover it otherwise.

Window place, panel widths and the last ten projects are kept in the [settings](units-and-types.md). A window whose screen is gone comes back on
one that is there.

## To build a tool

1. `window.tools().build("fillet", start, end)`. `start` runs when the tool is chosen, `end` when it stops without a result.
2. If the selection it needs is not right yet, change the table in `tool_register.cpp`. Toolbar, menus and tooltips follow.
3. A tool that is in no project type is added with `add()`. Better, give it a place in `data/`.

Tools that no issue has built are shown as in the mockup, disabled, and their tooltip says that they come in a later version. The menus Insert and
Project show the same actions. A built tool that cannot use the selection says what to select, as in "Select an edge first".

The active tool keeps its place however narrow the toolbar is: the smallest width of `ToolStrip` has room for it and for "More ▾".

To fill a region, put the content into it in `WorkspaceFrame`. Until then it shows its name or its empty text (R-TYPE-004.C6).

## Tests

| Program | What it covers |
|---|---|
| `project_files_test` | Saving, closing, opening, every Cancel, failing saves, read-only and newer files, restored projects |
| `start_screen_test` | Step 1 of the tutorials, units, names, keyboard, the last projects |
| `workspaces_test` | Places of the regions, rails, widths, tabs, shortcuts, the tree and the timeline |
| `tool_bar_test` | The switcher, which tools show, the active tool, "More ▾" |
| `status_bar_test` | What is selected, areas and lengths, the time of a rebuild, shortened texts |

`tests/shell/answer.h` presses the buttons of questions and cancels one that nobody expected, so a test fails instead of waiting. The dialogs for
files belong to the system, so a test replaces `askWhereToSave` and `askWhatToOpen`.

Things that cost time here: a `QTabBar` gives tabs without text an empty place; a card has to leave its parent before `deleteLater()`, or it
is still found for a moment; a `QScrollArea` takes the keyboard focus without showing it; a window with a project cannot be narrower than about 760 px;
fonts differ in width between the systems, so a test of a layout tries a range of widths and larger fonts, not a few sizes that fit here.

## Known limits

- **R-TYPE-004.C7:** the core works on the thread of the window, so a long rebuild holds it up. A background core comes with issue 27.
- **Start screen:** templates, samples and the tutorial are shown but cannot be used. The list of the last projects has one picture for all, and
  does not mark missing files. Dropping a file on the window does nothing. "Open last autosave" is not offered for a damaged file.
- **Regions with little in them:** the command search is disabled, the library names the shelves of the type or tool set and has nothing on them,
  the properties name only what is selected, and the hint bar has a few fixed sentences. The tree has no process chips, no right-click
  and no dragging; the timeline has no rollback bar.
- **Toolbar:** icons and names only. Pictures and their switch come with issue 38.
- **Printer and bed check** (SCR-SHELL-04.E5) is missing, since there are no printers yet.
- The project type in the window cannot be changed yet (issue 9).
