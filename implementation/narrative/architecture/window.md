---
title: Window and projects
---

# Window and projects

What the window shows, how a project is created, opened, saved and closed without losing work, and where an issue puts its tools and
panels. It realizes part of A-UI-1 and implements R-APP-011, R-APP-026, R-TYPE-003 to R-TYPE-006, R-TYPE-008, R-TYPE-015 and R-TYPE-016.

## Who does what

`src/shell/` is the code of A-UI-1. The shell reaches the core only through `hc_api.h`; the windows, tools and panels below send commands and read events and views.
What works in the 3D view on top of the camera, such as the tools of a sketch, is a [layer](viewport.md#layers) of it. `CameraTurn`, `ViewModes` and `ViewCorner` are parts of the view.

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
  frame --> find["CommandSearch<br/><small>SCR-SHELL-03</small>"]
  tools --> find
  selection --> status
```

| File in `src/shell/` | What it does |
|---|---|
| `start_window.h` | `StartWindow`: puts the others together. An issue should rarely need to change it |
| `start_screen.h`, `cards.h`, `pictures.h` | The start screen, its cards, and the pictures on them, drawn by code in the colours of the theme; its recent list, templates and samples: [Recent projects, templates and samples](start-screen.md) |
| `pictures_kinds.cpp`, `pictures_tools.cpp`, `pictures_stock.cpp` | The shapes of the pictures, one table each (`pictures_shapes.h`): types and the kinds to choose from (`type-`, `part-`, `hole-`, `drawer-`, `joint-`, `mate-`), tools (`tool-`), and stock and boards (`stock-`, `board-`, `proto-`). A new picture goes to the file of its area; `pictures.cpp` draws from all three |
| `project_files.h` | `ProjectFiles`: everything that replaces or closes the open project, with its questions; `folderOf()`, the folder suggested for its files |
| `export_mode.h`, `export_dialog.h` | "Export…" in the File menu and its dialog: [Export](export.md) |
| `import_mode.h`, `import_dialog.h`, `move_reference_dialog.h`, `imported_bodies.h` | "Import…" in the File menu, its dialog, and what references look like: [Import and references](import.md) |
| `project_name.h` | Which names a project may have |
| `workspace_frame.h` | `WorkspaceFrame`: the regions, and the shortcuts between them |
| `workspace_tabs.h` | `WorkspaceTabs` and `WorkspaceSwitch`: the workspace tabs, their shortcuts Ctrl+1 to Ctrl+5, and the camera place each workspace keeps |
| `top_row.h` | `TopRow`: the layout of the tabs, the type chip and the search field, which [always fits](#interface-scale) |
| `type_chip.h`, `library_rail.h` | `TypeChip`: the project type button and its menu, with "Show all tools" and "Tool sets…". `LibraryRail`: the [Library rail](library.md); `LibraryInsert` (`library_insert.h`) turns its Insert and the tree's Insert as into commands ([Inserting library parts](inserting-parts.md)) |
| `workspace_mode.h`, `workspace_mode.cpp` | `WorkspaceMode`, the [interface of a mode](#modes), and `WorkspaceModes`, the list that the frame and the window ask. `WORKSPACE_MODE_BAR_OVERRIDES` declares what Assembly and the open sketch override alike: bar, open state, Esc and search (#463) |
| `workspace_modes.cpp` | `buildModes()`: the one place that lists the modes of the window, one line each |
| `sketch_in_place.h`, `bodies_button.h` | The sketch that is selected and shown in the 3D view, and the switch for the bodies while a sketch is open: [3D view](viewport.md) |
| `sketch_part.h`, `parameters_mode.h` | The modes that exist: the sketch (with its bar, banner, marks and rule list) and the parameters panel |
| `model_selection_mode.h` | `ModelSelectionMode`: what the hint and the properties say when no other mode does, the active tool and the selection. It joins last and stays last |
| `workspace_frame.h` (hint row) | The hint, a small picture beside it, and up to three choice buttons a mode offers; `guided_help.h` gives the hint its form and puts the step card above the properties: [The hint bar and the error coach](hints-and-coach.md) |
| `side_panel.h` | `PanelArea`: the panels, their widths, and the rails below 1440 px |
| `model_tree.h`, `name_field.h` | The model tree and the Sketches tab. They show and change the selection. A double-click on a name, F2 or Rename in a row's menu (`rowMenu()`) puts a `NameField` over the row (#269). On Enter the field hands a changed name to the tree, which sends `rename_part` or `rename_feature`, and the core refuses an empty or taken name with the reason the field shows under itself. Enter on a sketch row opens the sketch. Edit and Delete in the menu go to the history bar's `Timeline::edit()` and `remove()`. The Sketches tab is `SketchShelf` around the list of sketches, and a sketch's menu has Tags…: see [the Sketches panel](sketch-copies.md) (#61) |
| `properties_name.h` | `PropertiesName` (#264, R-APP-029): a `NameField` built as a panel field labelled "Name" at the top of the properties, above the heading, the Corners panel and the Constraints. It names the open sketch; else, while no tool is on, the part whose row alone is chosen in the tree (`ModelTree::chosenPart()`) or the one step or sketch selected. On Enter or when the field is left with a changed name it calls `renameIn()`, the same `rename_part` / `rename_feature` the tree sends; a refused name goes back and its reason stays under the field, with the accessible role of an alert. It follows `Project::changed`, so undo and a rename in the tree show at once. The same header has what places the woodworking lines below the process of a body: `insertUnder()` puts a widget under the one with a given object name, `putUnderProcess()` sets up a line of words and puts it under the process |
| `timeline.h`, `history_mode.h` | The history timeline, and the mode that gives its hint: [The history of a part](history.md) |
| `tool_register.h`, `tool_bar.h` | The tools and what they can work on; the toolbar with the switcher and "More ▾" |
| `tool_button.h`, `tool_card.h`, `picture_toggle.h`, `picture_offer.h` | A button for a tool, and the header of a group; the hover card of a tool; the button that shows or hides the pictures (`PictureToggle`, a `CompactButton`); the one offer to hide them ([Pictures on the toolbar](#pictures-on-the-toolbar-38)) |
| `extrude_mode.h`, `shape_mode.h`, their base `model_operation_mode.h` and their panels | The modes of Extrude, Push-pull, Revolve, Sweep and Loft: [Extrude, Revolve, Sweep and Loft](model-tools.md) |
| `tool_words.h` | What a tool does in a few words, its other names, key and picture, and what it has to have selected |
| `sketch_tools.h`, `sketch_shape.h`, `sketch_values.h`, `sketch_glyphs.h`, `sketch_picks.h` | [Drawing in a sketch](sketch-drawing.md): the tools, the fields, the signs of rules, selecting and dragging |
| `sketch_rules.h`, `sketch_rule_kinds.h`, `sketch_marks.h`, `sketch_sizes.h`, `sketch_constrain.h`, `rule_list.h`, `rule_picker.h`, `mark_toggle.h` | [Rules of a sketch](sketch-rules.md): the list, the marks and their filter, the picker |
| `sketch_placement.h`, `sketch_mode.h`, `sketch_canvas.h`, `sketch_bar.h`, `sketch_offer.h` | [Sketches](sketches.md): choosing a place, the open sketch, its toolbar, the pop-over |
| `command_search.h`, `search_index.h` | The command search, and what it finds in which order. `setMore()` adds what is no tool of the project, such as the rules while a sketch is open |
| `type_dialog.h` | Project type and tool sets, DLG-SHELL-01 |
| `parameters_panel.h`, `parameters_tree.h`, `parameters_editor.h`, `paste_parameters_dialog.h`, `lock.h` | The [Parameters panel](parameters.md#the-panel), its list and the fields in it, the dialog that adds a set, and the padlock |
| `value_field.h`, `value_dialog.h`, `new_parameter_dialog.h`, `uses_popup.h`, `name_list.h`, `popups.h` | [The field for a value](#a-field-for-a-value) and all that belongs to it |
| `floating_card.h` | `FloatingCard`: the base of [every card over the view](#a-card-over-the-view), fields and cards of buttons alike |
| `choice_button.h` | `ChoiceButton`: one of a few buttons of which one is on, with a bar along its foot and not only another colour; it may have shorter words for a crowded row (`setShortText()`, `setCompact()`), its tooltip then starting with its words; `beNarrow()` lets it be hardly wider than its words, where three stand beside each other in a panel (#109) |
| `compact_button.h` | `CompactButton<Button>`, the base of `ChoiceButton` (a `QPushButton`) and `PictureToggle` (a `QToolButton`) (#238): the compact form for a crowded row (`setCompact()`, `isCompact()`, `fullWidth()`), and the tooltip that then begins with the button's words (`compactTip()`). A button says what its compact form shows and whether it has one now (`hasCompactForm()`), and draws and measures it itself |
| `window_watch.h` | `WindowWatch` (#238): the window a widget is in, with the widget as its event filter, so that it hears the window's resize. `follow(this)` in `showEvent`, `resized(object, event)` or `watches(object)` in `eventFilter`. The toolbar and the timeline watch the window's height this way |
| `render_image.h` | `renderImage()` (#238): a picture painted with Qt (`Format_RGBA8888_Premultiplied`) as the renderer takes it (`render::Image`); the labels and marks drawn in the 3D view and the view corner use it. `paintedPicture()` sets up a clear picture and its painter for a label, that of a value and that of a gap or overlap (#405) |
| `status_bar.h`, `click_label.h` | Save state, units, what is selected, one message: that of the mode, then for 5 s the time of a rebuild. `ClickLabel` is the text that can be clicked, also with the keyboard |
| `interface_scale.h`, `interface_style.h` | The [interface scale](#interface-scale), and the style that draws Qt's controls at it |
| `sketch_command.h` | `newId()` and `commandText()`: the text of a command and the ID that groups a drag or a tool's commands into one undo step |
| `rebuild_mode.h`, `rebuild_state.h` | [Rebuilding the model](rebuilding.md): the banner of the last good model, the progress line, and the marks in the tree and the timeline |
| `sketch_note.h` | `SketchNote`: what the hint bar says for 4 s about something that just happened in a sketch (UXR-SKETCH-003 C2) |
| `steady_scroll_area.h` | `SteadyScrollArea`, which dialogs use, see [Interface scale](#interface-scale); `FittingScrollArea`, which panels use: as high as its content while there is room |
| `scroll_dialog.h` | `scroll_dialog::fill`, `wantedSize` and `fit`: the frame of the export, import and printer dialogs (a `SteadyScrollArea` above the buttons) and the size that they ask for, written once (#309) |
| `warning_sign.h` | `drawWarningSign()` and `WARNING_SIGN`: the red triangle with an exclamation mark, scaled with the interface, drawn on a failed step of the timeline (`timeline_step.cpp`) and as a label in the view of the export mode (`export_mode.cpp`) |
| `src/shell/wrapped_label.h`, `src/shell/wrapped_label.cpp` | `WrappedLabel` (A-UI-1; #28): a plain text that goes on in the next line also within a name without spaces, with "…" when it has fewer lines than it needs, its tooltip and its accessible text holding all of it. The repair card (`repair_card.cpp`, [naming](naming.md)) uses it for the sentences of its rows (`sentences()`), and `print_feature_panel.h` for the reason it gives (`m_why`) |
| `short_label.h` | A line of text with "…" at its end or in its middle, where there is no room for all of it |
| `latest_job.h`, `window_thread.h` | `LatestJob`: [work beside the window](#state-and-threads) whose latest result alone counts; `onWindowThread()`, the check that the shell's state is touched on the window's thread |
| `read_soon.h` | `readSoonAfterChanges()`: the CAM tab and the cut list read the project again soon after its changes while they are shown (#405) |
| `titled_column.h` | `titledColumn()`: the column of a panel that begins with its title in bold, for Corners and the sketch pattern (#405) |

`Project::isClosed()` is true until something was created, opened or restored, and the start screen shows as long. There is always a document
in the core; an empty one stands in when no project is open.

`Project::query(view, arguments)` reads a view of the document with `hc_query` (R-APP-916), such as `project` or `outline`, as JSON. It
changes nothing; the [tutorial steps](acceptance.md) check their results with it.

## State and threads

A-UI-1 K2 keeps the window from waiting, and K6 says what may come back from a thread. Three rules keep both in the shell:

- **One owner per piece of state.** `Project` alone writes the copies of the model that the windows read: `features()`, `bodies()`,
  `rebuild()`, `parts()`, the units, the save state, and the history that `history()` keeps until the next change ([History](history.md)). Its `read*` functions write them from the core's events, and each asserts
  `onWindowThread()`. The thread of the core only wakes it through `hc_on_rebuild` (A-API-1 P18): the callback sets a flag and queues one
  `poll()`, which reads the events on the window's thread. A `LatestJob` owns the input of each job, its thread and its result until it
  hands the result over; from then on its owner keeps it.
- **No widget is touched from a worker.** The work gets a copy of what it needs, which the window's thread may read but never changes,
  and returns a result. Anything that shows it happens after the hand-over.
- **A result carries what it was made for.** The hand-over gets the input with the result, and comes only when nothing newer was asked
  for and the owner still finds that input current.

`LatestJob<Input, Result>` (`src/shell/latest_job.h`) is the one way to run work beside the window. Its owner gives it three functions:

| Function | Runs on | What it does |
|---|---|---|
| `Work(input, token)` | The job's thread | Computes the result; looks at `token.isCancelled()`, or passes `token.flag()` on, and returns early |
| `IsCurrent(input)` | The window's thread | Whether a result for that input still belongs to what is on the screen |
| `Deliver(input, result)` | The window's thread | Takes a result that is still wanted. Called once at most per job |

```mermaid
sequenceDiagram
  participant O as Owner (window's thread)
  participant L as LatestJob
  participant T as Job's thread
  O->>L: start(input)
  L->>L: cancel the job before, if any
  L->>T: Work(input, token)
  O->>L: cancelIfOutdated() / cancel() / start()
  L-->>T: token cancelled
  T-->>L: finished (queued to the window's thread)
  L->>L: join the thread; newest job, not cancelled, IsCurrent(input)?
  L->>O: Deliver(input, result)
```

`start()` cancels the job before it and starts the next at once; the cancelled one stops when its work sees the token and is joined when
its thread has finished, and at the latest by the destructor, which cancels every job and waits for them. No thread is detached, so no
work outlives its owner: the owner declares its `LatestJob` last, so that it goes first. `isRunning()` and `input()` tell the owner what
the newest job works on, and `cancelIfOutdated()` stops it early when `IsCurrent` no longer holds. A work that throws hands nothing over.

`BottomView` is the first user: the input is the scene, the length of a dash and the ghosts when only the dashes are to be cut again;
`IsCurrent` asks whether the view still has the same bodies; each picture calls `cancelIfOutdated()`, and a new search starts while
none runs. `SketchRules` is the second (#177): the conflict card opens with its first way out, and the input of the job is the
number of that question with an apart view of the core (A-API-1 P19), which holds its own copy of the model, so the job never reads the
window's model; `IsCurrent` asks whether the same question is still open, `Deliver` gives the card all its ways
([Rules of a sketch](sketch-rules.md)). An answer, Esc or a change of the sketch cancels it, and the core looks at the stop flag before
each way it tries. Previews and the history timeline can follow the same way.

The profile store's sync with a folder (`profile_store.cpp`) is the one thread of the shell that does not go through it: it is detached
on purpose, so that a drive that hangs cannot keep the app from closing, and it hands its result to the store the same way, on the
window's thread and only to the job it started.

`latest_job_test` covers it: a result is handed over once and on the window's thread, an outdated input and a cancelled job hand nothing
over, a second `start()` cancels the first, and destroying the owner waits for every thread. It also runs clean under the thread and the
address sanitizers.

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
- `~StartWindow()` hides the window before anything in it goes. A window that is destroyed while it is active still loses the focus, and its tools, such as
  Trim with T held, hear of that; without the hiding they would be gone already. It then deletes the frame, before the selection and the tools that everything in the frame refers to.
- A file from a newer HackCAD and a project type that this computer lacks have their own messages (SCR-SHELL-01.S6, SCR-SHELL-02.S10).

A project without a file keeps its name in the core and in the recovery data. Once it has a file, the file's name is the project's.

## Regions and workspaces

There is one set of regions and one 3D view. A workspace changes what is in them, never where they are. Each workspace remembers its
camera, and the selection and the undo list belong to the project, so a change of tab cannot lose them. An active tool ends as with Esc, and so does [Pan or Orbit](viewport.md).

From 1440 px, times the [interface scale](#interface-scale), the panels are beside the view; their edges can be dragged and the widths are remembered. Below that, rails with icons remain, and a
panel opens over the view. It has a window of its own then, because the [3D view](viewport.md) would cover it otherwise.
A tool whose fields are in the properties (Extrude) opens that panel over the view when something is picked, and again when the window has
become narrow, which closes the panels (`PanelArea::narrowChanged`, #29). `appearance_test` does not count what such a panel covers, the buttons
of the view and the hint, as lying under its controls.

Window place, panel widths and the last ten projects are kept in the [settings](units-and-types.md). A window whose screen is gone comes back on
one that is there.

## To build a tool

1. `window.tools().build("fillet", start, end)`. `start` runs when the tool is chosen, `end` when it stops without a result.
2. Its description, its `brief` of three to five words, other names, key and picture, and the selection it needs, are one row of the table in
   `tool_words.cpp`. Toolbar cards, the hover card, menus, tooltips and the command search follow.
3. A tool that is in no project type is added with `add()`. Better, give it a place in `data/`.

The Model set of every type begins with the common tools of `data/common_tools.json` (Sketch, Extrude, Revolve, Sweep, Loft, Fillet and
chamfer, Hole, Pattern, Mirror, Combine, Measure), then the type's own tools from its profile, then those added with `add()`, such as
Parameters: `ToolRegister::tools()` keeps that order, and `ToolStrip` moves the last ones into "More ▾" first, so a narrow window keeps the
common tools on the bar (R-TYPE-017). A profile never lists a common tool; the core drops one that a space's profile lists.

Tools that no issue has built are shown as in the mockup, disabled, and their tooltip says that they come in a later version. The menus Insert and
Project show the same actions. A built tool that cannot use the selection says what to select, as in "Select an edge first".
A body or step in the selection, as after every new step, also offers the tools that then ask for a face, an edge or a region of it: Extrude, Hole, Hole wizard, Pocket, Fillet, Chamfer,
Inlay, Turning and Edge profile (#424).
A finished sketch in the selection (a `Kind::body` item whose id is a sketch feature) is the use `Sketch`, not `Body` (#249, R-TYPE-017 C7):
Sketch, Extrude, Revolve, Sweep, Loft and Measure take it; Pattern, Mirror, Combine, Hole and Fillet ask for something else ("Select a sketch
first" is the hint of a tool that needs one).

**A tool of Model starts in Model** (#395). The History bar and the tree are there on every tab, and in Assembly, Drawing, CAM and Print a click is
for something else: a placed part, the zero of a job, a part on the plate. So `ToolRegister` sends `modelWanted()` before any tool starts, and
`WorkspaceFrame` goes to Model, which closes what was open on the other tab, such as Job setup. This holds for a step that is opened again too. A
tool that has another place says so once with `worksAnywhere()`: Measure, Job setup (it goes to CAM) and Print plans (a dialog). A new tool needs nothing.

A tool that needs a selection and is started without one, from the command search or by its key, is active at once, and the hint bar asks for what it needs.
The keys of tools are single letters. They work while a project is open, and not while somebody types.

"Show all tools" in the menu of the project type puts every registered tool on the toolbar, by craft: first, in All crafts, the common tools, then those that several crafts share. What
does not fit is in a menu for each craft under "More ▾". The choice belongs to the member, not to the project.

While a sketch is open, `ToolRegister::hold(why)` disables every tool, and each gives `why` as its reason. `hold({})` lets them go. A [mode](sketches.md) of its own toolbar works the same way.

The active tool keeps its place however narrow the toolbar is: the smallest width of `ToolStrip` has room for it and for "More ▾".

### Groups that shrink

With "Show all tools" on, each craft begins with a `GroupHeader`, "▾ Motion" or "▸ Motion · 4". A click, Space or Enter asks for the other state; with Option (Alt)
it asks for this group alone.

```mermaid
flowchart LR
  header["GroupHeader<br/><small>toggled(alone)</small>"] --> strip["ToolStrip<br/><small>toggled(title, alone)</small>"]
  strip --> bar["ToolBar::toggle()<br/><small>shrunkWanted(names)</small>"]
  bar --> settings["Settings::setShrunkGroups()<br/><small>the member's profile</small>"]
  settings -->|shrunkGroupsChanged| set["ToolBar::setShrunk()"]
  set --> strip
```

`ToolStrip::arrange()` gives out the width in this order:

1. Every header, the active tool and "More ▾" if it is needed.
2. The tools of open groups from the left. The rest goes into the menu, so the last group's tools go first.
3. The names of shrunk groups in full. Before a tool goes into the menu they get shorter, to about six letters (`readableWidth()`), and only as far as it helps.
4. In a row narrower than that, all headers get shorter by one common limit, down to `smallestWidth()`.

- A group opened by its header shows its tools (R-TYPE-015 C8, #255). Since the common tools come first, "All crafts" alone fills a row of 1280 px, and the tools of a craft opened after it all went into "More ▾". `ToolBar::makeRoomFor()` lays the bar out with the wanted list and, while one of the group's tools is not shown, adds the open groups before it to the shrunk ones, the nearest first; the result goes out by `shrunkWanted()` as for a click, so it is stored for the member.
- `makeButtons()` makes new buttons only when the tools differ. A header that is used must stay the same widget, or it loses the focus.
- Names that no group has stay in the list of shrunk groups: another version of the app, or a space, may have them.
- The tool-set switcher shows one set at a time, so nothing has a header there. `ToolStrip::Section` would take one: it needs only a title.

### Text on the toolbar

- **Size:** `ToolBar::useFont()` gives the tools the size of the app's font, because macOS has a font of 10 pt for every `QToolButton`. The bar's height
  comes from the font too: 34 px at 13 pt with compact buttons, 99 px with picture cards (104 px in the macOS window), more when the text is larger. It follows `QApplication::setFont()`, so never set a size or a style sheet on
  one of its buttons: a style sheet keeps the old font. The interface scale uses the same way.
- **A tool that cannot be used** is drawn by `ToolButton` in the palette's `PlaceholderText`, without a reaction to the pointer; its tooltip says why. This is so for
  disabled actions, and with "Show all tools" on also for tools that start but first ask for a selection. The menus under "More ▾" use the same grey.
### Pictures on the toolbar (#38)

- **Cards or buttons:** `ToolBar::setPictures()` follows `Settings::showsPictures()` (guided mode until the member chooses, R-TYPE-011 C3) and sets
  `ToolStrip::setCards()`: each `ToolButton` then draws its picture (56 × 40 px), its name and its `brief` itself in `paintEvent`. The sketch
  toolbar never shows cards. In a window lower than `ToolBar::LOW_WINDOW` (640 px at 100 %) the bar shows buttons and hides its toggle, the setting unchanged;
  the bar hears the window's resize through a `WindowWatch`.
- **The toggle** "Hide tool pictures" / "Show tool pictures" (SCR-SHELL-05.E5) is a flat small button at the right end; it emits `picturesWanted`, which
  `WorkspaceFrame` hands to `Settings::setShowsPictures`.
- **The hover card** (`ToolCard`, a tool-tip window) shows after the pointer has rested 500 ms (`ToolStrip::REST_MS`) on a compact button, under it, or
  above it at the bottom of the screen. It replaces the tooltip and goes on leave or press.
- **The offer** (`PictureOffer`, SCR-SHELL-05.E6) is a strip under the toolbar. It counts `Settings::toolUses()`, which `StartWindow` adds to whenever a
  tool starts, over the built tools on the bar (`ToolBar::shownTools()`), and shows once at 20 uses each; either answer sets `picturesOffered`.
  While the row shows no card (a low window, or one so narrow that every tool is in its menu) it hides and waits. The screen tests open it
  in the state "offer due" of SCR-SHELL-05 (`tests/shell/screens/shell_tools.cpp`).

- **Smaller text**, such as a description, takes `smallFont()` from `theme.h`: 1.5 pt smaller, not below 11 pt on macOS or 8 pt elsewhere.

To fill a region, put the content into it in `WorkspaceFrame`. Until then it shows its name or its empty text (R-TYPE-004.C6).

## Interface scale

Settings > Appearance sets it, from 100 % to 200 % in steps of 25 %. It is in the member's [profile](units-and-types.md); a profile without it, or with another
number, opens at 100 % or the nearest step.

**Decision: HackCAD scales itself; Qt's own scale factor is not used.** R-APP-026.C1 asks for a change at once and without a restart. Qt reads
`QT_SCALE_FACTOR` once, before the application starts, and the function that changes it later is private, does not touch open windows, and would scale the
window of the 3D view a second time. The price is a rule for everyone who writes a size:

> Every size in the code is the size at 100 %, and goes through `interface_scale.h`.

| Where the size is | What to use |
|---|---|
| Painted in `paintEvent()`, or returned from `sizeHint()` | `scaled(8)`, asked for each time |
| Set once on a widget or a layout | `setScaledMargins()`, `setScaledFixedWidth()` and the like, or `whenScaled(owner, fit)` for anything else |
| A font | Nothing, when it is the app's or comes from `smallFont()`. One that was set on a widget has to be set again in `whenScaled()` |
| The size of a dialog | `fitToScreen()` when it is made and `fitWhenScaled()` for later, with its content in a `SteadyScrollArea`; the export, import and printer dialogs do both through `scroll_dialog::fit()` and ask `scroll_dialog::wantedSize()` for the size. A pop-over (the rule list, the offers) opens with `showBeside()` |
| The room between the label and the field of a form whose long rows wrap | A margin of the label; the spacing of the form is 0 |
| A drop-down as wide as its longest choice, whose choices change while it is shown | Not `AdjustToContents` left on: [why](#a-drop-down-that-changes-its-own-width) |
| A position of the mouse, or how far a drag goes before it counts | Never scaled. Only the reach for picking a vertex or an edge is |

```mermaid
flowchart LR
  choice["Settings::setScale()"] -->|scaleChanged| set["setInterfaceScale()"]
  set --> style["Style and fonts<br/><small>InterfaceStyle, applyInterfaceFonts()</small>"]
  style --> fits["Every whenScaled()"]
  fits --> forget["Remembered sizes<br/>are dropped"]
  forget --> windows["Every fitWhenScaled()"]
```

- It comes on top of the system's scale: the units of Qt stay those of the desktop, and the 3D view still draws one pixel for one pixel of the screen.
- `InterfaceStyle` draws the app at every scale and in every theme (#352). At 100 % it leaves the sizes of Qt's Fusion style as they are.
- **It can always be undone.** Dialogs are never larger than the screen and scroll, so "Interface scale" can be reached at 200 % in a window of 1280 × 800, by the menu, the
  command search and the keyboard.
- **A window looks the same whichever way it got its size**: opened at a scale, or changed to it from a smaller or a larger one. Three things of Qt stand in the way.
  A `QScrollArea` decides about its scroll bar from the room there was before, so where the content fits without the bar but not beside it, both stay;
  `SteadyScrollArea` shows the bar only when the content does not fit without it. A `QFormLayout` that wraps long rows forgets its spacing when it decides, and
  cuts off the field's text just above that width, so the spacing is part of the label. And layouts keep sizes from before a window has its letters;
  `makeRoomToHit()` makes them ask again. Where "Theme" and its choices do not fit beside each other, the choices go below the word.
- **When there is little room**, at more than 100 % only: the start screen puts its parts below one another, tabs lose
  some of their padding, the search field shows as much of its words as fits, headers of groups show fewer letters, and the report dialog shows fewer lines.
- **The top row always fits** (#189, SCR-SHELL-02.S11). `TopRow` (`top_row.h`) is the layout of the tabs, the type chip and the search field. While the row is as
  wide as its usual least width it lays them out as a plain `QHBoxLayout`, so nothing changes for normal letters. Below that it places them itself, because
  `QHBoxLayout` would take the missing room from every part alike: the search field shrinks to `SearchField::iconWidth()` and draws only a magnifier, with
  the search's name and shortcut in its tooltip, and the tabs get what is left, down to `WorkspaceTabs::leastWidth()`. There the tab bar shortens names with
  "…" and shows the whole name and shortcut in the tooltip of a shortened tab. `WorkspaceTabs` shortens them itself (`shownText()`), not with
  `QFontMetrics::elidedText()`: that measures without rounding, and so shortened "CAM" and "Print" on tabs as wide as they asked for wherever the width of the
  name rounds down, as with the fonts of GitHub's machines. A tab as wide as its `tabSizeHint()` always shows its whole name; at its least width
  (`minimumTabSizeHint()`) it shows the first letter and "…" with less padding, where `QTabBar` would keep two letters and "...". Measured at 200 % in a 3D
  print project with letters twice as wide: tabs 891, chip 205, search icon 40, window 1280 (it was 1312 with a search field of 160). With letters three
  times as wide the row needs 973 px on the Mac (1243 with Qt's least tab widths, 1524 on Linux and 1346 on Windows with those).
  Once the top row could be that narrow, the status bar set the window's least width, and it kept the one for the letters before
  for a round of events: `QStatusBar` keeps its parts in a layout inside its own, which Qt does not tell of a part's new size.
  `StatusBar::changeEvent` asks every layout of the bar again when the letters change (as #172 did for the bars).
- **The selection summary** (SCR-SHELL-04.E3, R-APP-011 C2, #252). `StatusBar::showSelection()` counts faces, edges, corners and bodies, with the
  area or length where every item has one. A sketch selected outside sketch mode is held as an item of kind body named by the sketch, so it was counted as
  "1 body"; only the solid bodies of `Project::bodies()` count now, and a sketch alone leaves E3 blank and hidden, as with no selection.
- **Sentences go on in a second line** (#219). With letters twice as wide, three screens kept their words only by wrapping them. On the conflict card
  (DLG-SKETCH-03) "Remove another rule instead" is a `SentenceButton` like the three buttons above it, which takes the menu arrow out of the room of its
  text (`arrowRoom()`): with such letters it is 326 × 40 px at 100 % in two lines, and with normal letters 326 × 26, one pixel higher than the
  `QPushButton` it was, as high as its neighbours. The two lines of the tutorial card on the start screen (SCR-SHELL-01.E10) wrap, since the card is
  as wide as its picture: 218 × 257 px at 100 %. The tabs of the parameters panel (SCR-PARAM-01) no longer scroll, whose two arrows lay on top of
  each other at 200 %: they keep their whole names, and where the search field and + Add do not fit beside them the panel's existing flip puts those
  in a row below (tabs 416 px wide at 200 %). With normal letters all three look as before. Measure from my plate in the library rail is a
  `SentenceButton` too (#83, `src/shell/sentence_button.h`): as a `QPushButton` its words made the rail wider at large scales.
- **Not scaled:** the menu bar at the top of the screen on macOS, title bars, and the dialogs for files. The system draws them.
- macOS has fonts of its own for some sorts of widgets. `QApplication::setFont()` takes them away, so `applyInterfaceFonts()` gives each back at its new size.
- The theme "System" follows light and dark, not the system's setting for more contrast.

#### Outlines

The lines of Fusion are only a little darker than the ground: 1.0 to 1.2 to 1 around an empty tick box in the dark theme, 1.7 to 1.9 to 1 in the light one.
`InterfaceStyle` draws over them (R-APP-026.C8, #352):

| What | Light and dark | High contrast |
|---|---|---|
| Tick boxes (also in lists, menus and the titles of groups), radio buttons, text fields, drop-downs, number fields | `PlaceholderText`, the colour of quiet text | `WindowText`, dotted when greyed out |
| The same with the keyboard focus | `viewColours().accent`, twice as thick; `Highlight` has only 2.8:1 on the dark window | the same |
| A box in a selected row | `WindowText`; in the colour of the row's own text, boxes of rows that touch would run into one | the same |
| Buttons, tabs, frames, menus, tooltips, scroll bars, sliders | as Fusion draws them | `WindowText`, with the focus `Highlight` |

- A drop-down has `State_Selected` while it has the focus, so only the box of a row or an entry looks at that state.
- `QApplication::style()->name()` is empty, because `InterfaceStyle` is a `QProxyStyle`; the name `fusion` is that of its `baseStyle()`.
- Not changed: an entry of a menu that is one of several shows a dot when it is chosen and nothing when it is not, and the boxes in menus do not grow with the interface scale.

### A drop-down that changes its own width

A `QComboBox` set to `AdjustToContents` resizes itself to its own size hint 20 ms after its choices change, whatever the layout gave it. The layout puts it
right in the next round of events, so for a moment the box is as wide as its longest choice, not as wide as its card. In the card DLG-SKETCH-04 that was
139 px instead of 191 at 125 % and 179 instead of 248 at 175 %. The screen check met that moment now and then, and the full test run failed (#364).
The scale was not the cause: the check compares a window that lived through a change with a freshly opened one, and here the fresh one was wrong.

`NamedFeaturesCard::fill()` therefore sets `AdjustToContents` for a moment after the names change, which makes the box measure them anew, and then
`AdjustToContentsOnFirstShow`, with which Qt leaves the width to the layout. No other drop-down of the app uses `AdjustToContents`.

## Modes

What the open sketch says in the hint bar, what the properties panel names, which bar takes the place of the toolbar, what Esc ends and what the
search and the menus gain is not known by `WorkspaceFrame` or `StartWindow`. Each is the answer of a `WorkspaceMode`, and the frame asks every
registered one when anything changes (`showModes()`).

| A mode answers | What the frame does with it |
|---|---|
| `hint()`, `hintIsNeeded()` | The first mode with a hint wins over the tool and the selection; a view mode (Pan, Orbit) still wins over all. `hintIsNeeded()` is for hints that show also when the guided setting is off |
| `hintFades()`, `hasPicked()`, `besideHint()` | Whether the hint gets shorter as the tool is used, whether a pick that a [step of the tool](hints-and-coach.md#guided-mode) names is there, and a widget left of the hint |
| `status()`, `useStatus()` | The first answer is the message of the status bar, such as what is still free in a sketch. With a `use` the text is underlined and a click calls `useStatus()` |
| `name()`, `properties()` | The first answer replaces the names of the selection, and the standard text; the name of a tool still wins over a mode's |
| `bar()`, `isOpen()` | The bar of the first open mode is shown instead of the toolbar; all other bars are hidden |
| `overView()` | A widget over the 3D view; it takes the place of the view in the order of F6 while it shows |
| `wantsEscape()`, `escape()` | The last step of Esc, after the view modes and the panels: the first mode that wants it. The key is enabled while any does |
| `searchEntries()`, `useEntry()` | Entries added to the [command search](#command-search), and what a chosen one does |
| `menuItems()` | Items for the menus named by object name, such as `editMenu`; `StartWindow` puts them there and takes them back |
| `projectStarted()`, `workspaceLeft()` | A project begins; another workspace is chosen |

Every answer has a default of "nothing to say", so a mode overrides only what it has. A mode is a `QObject` listed before `WorkspaceMode`, and its
last act in the constructor is `join(host.modes)`. `ModeHost` gives it the project, the settings, the selection, the tools, the 3D view, the tree and the
timeline, the project types and the workspace switch, and the layouts to build into (`bars`, `aboveView`, `hintRow`, `properties`). It adds its widgets
there and keeps them in `QPointer`s that its destructor deletes. A part of the status bar is given by `statusPart()`, which `StartWindow` adds with
`StatusBar::addPart()` once the frame is built (the bed check, SCR-SHELL-04.E5: [Printers and the bed check](printers.md)).

**Lifetime.** A mode may keep references to everything in `ModeHost`: a mode is a child of the frame, and `~WorkspaceFrame()` deletes its modes, the last one first, while the tree, the timeline, the
view and the bars are still whole. A mode that is deleted earlier leaves the list and announces the change, so the toolbar, the hint and the menus come back
without it. A mode with another owner, as in a test, may outlive the window: the list nulls that mode's pointer to it.

**Tab order (R-APP-025.C2).** `WorkspaceFrame::arrangeFocus()` sets it after the modes are built and whenever they or the panels change: the toolbar or the bar of the open mode, the tree, what is above the view, the view, what a mode put after the hint (the mark filter), the properties and what a mode put into them (the rule list), what lies over the view (the parameters panel), the timeline. It goes by the layout each part was built into, so a mode does nothing for its place; inside a part the order is its own. `focus_order_test` walks it.

**To add a mode** (such as #18, the history timeline, extrude or measure): write its class in files of its own, override what it has to say, and add
`new XMode(host);` to `buildModes()` in `workspace_modes.cpp`. The order there is the order in which modes win. `ModelSelectionMode` joins with `joinLast()`, so it stays behind every mode that joins after it, also one of a test. Neither `workspace_frame.cpp` nor
`start_window.cpp` changes. `workspace_modes_test` shows a mode of the kind with fakes; `frame_texts_test` fixes what the three places say in each state.

## A field for a value

Every number that a formula may give is typed in a `ValueField`; what it does is on [Parameters and formulas](parameters.md#the-value-field). A dialog of a
feature gets one like this:

```cpp
auto *field = new ValueField(project, u"length"_s); // or number, angle, yes_no
field->setOwner(feature, u"distance"_s);            // whose value it is: not counted among its other uses
field->setLabel(tr("Distance"));                    // for screen readers, and for the name that Make parameter suggests
auto *label = new QLabel(tr("&Distance:"));
label->setBuddy(field->line());
field->setFormula(formulaNow);

connect(field, &ValueField::formulaChanged, this, [=, this](const QString &formula) {
    // ONE command, with the new parameters in it, so that one undo takes back both
    const auto refused = change(formula, createArgument(field->create()));
    if (!refused.isEmpty())
        field->refuse(refused); // the text stays, the reason stands below, the former formula is in use again
});
closeOnEscape(*this, *field);
```

- `change()` stands for whatever sends the command of the feature; it gives the reason of a refusal, or an empty text.
- OK calls `enter()` first. It is false for a text that has no value, and then the dialog stays open. `entered()` comes after Enter.
- Align the label and the field at their tops: the field grows by a line for a result or a reason. Let the dialog grow with it.
- After a change from elsewhere, such as an undo, call `setFormula()` again, but not while `isEdited()`: that would take away what somebody types.
- The size of a sketch goes through `SketchRules::add()` or `change()`, so that a [clash opens the card](sketch-rules.md#when-a-rule-clashes).
- For a single value without a place of its own call `askForValue()` with a `ValueToChange`. It is the whole dialog, with all of the above.

Do not check names, ask for values or make parameters in the dialog: the field does it, the same way everywhere.

## A card over the view

What floats over the 3D view derives from `FloatingCard` (`floating_card.h`, #182, #222): the fields beside a drawn shape (`SketchValues`), a
value in place (`ValueInPlace`), the conflict card (`SketchClashCard`) and the repair card (`RepairCard`). The base gives each of them:

- a child of the view on the background of fields, with the arrow for a cursor, and its own native window where the graphics card draws into the
  view's window (`needsWindow`);
- clicks that stay on the card: a press beside a field or a button is not the view's, and the camera stays free;
- `isEntered()`: the focus is in it, or comes back here when the window is active again (`SketchValues` says it for its fields itself);
- for a card of buttons, the focus going round them: Tab and Shift+Tab (`focusNextPrevChild()`) and the arrow keys step through `buttons()`,
  from none to the first and round at the ends, which a Mac does not do for buttons of itself;
- `keepClearOf(widget)` and `moveClearOfCorner(place, edge)` (#357), for a card that stays off the cube and its buttons in the corner: the card
  is moved to the place it asked for, or, where it would lie over the widget with `edge` around it, below it, or else to its left. The card
  watches the view and the widget and fits itself again when `isAroundIt()` names what was resized or moved; `farthestPlace(edge)` is the
  right-most and lowest place in the view. `NamedFeaturesCard` and `OverlayCard` use these, each with its own size and starting place;
- `Edge::Frame`, the frame of the style, or `Edge::Line`, a line of 2 px at the interface scale in `lineColour()`, which is read each time
  the card is drawn: red for the conflict card, red or amber after the step for the repair card.

A new card of buttons, such as the distance of Extrude or the radius of Fillet, needs:

```cpp
class DistanceCard : public FloatingCard {
    Q_OBJECT
public:
    DistanceCard(QWidget &view, bool needsWindow) : FloatingCard(view, needsWindow, Edge::Line) {
        // the fields and buttons, then for each button that the keys should reach:
        //     button->installEventFilter(this);
        makeRoomToHit(*this); // targets of 24 px
        hide();
    }

protected:
    QList<QAbstractButton *> buttons() const override; // those that can be used now, in reading order
    QColor lineColour() const override;               // only with Edge::Line
};
```

- An `eventFilter()` of its own ends with `return FloatingCard::eventFilter(watched, event);`, or the arrow keys stop working.
- `arrowKey(key)` changes what an arrow key does: the repair card leaves Left and Right to the base and goes through its candidates with Up and
  Down.
- What stays the card's own: its texts, its size in the view (`sizeIn()`), its place, `enter()` with what it announces, and what each button does.
- A card of fields, such as `SketchValues`, keeps the frame of the style and gives no buttons; it states its own `focusNextPrevChild()` where Tab goes
  through its fields.

## Command search

Ctrl+K, ⌘K on macOS, or the field at the top opens it. The field in the window is only a button that looks like one: the search has its own field in a popup
over it, so the window keeps its focus for afterwards.

- **What is found:** every registered tool, the shelves of all types and tool sets, and the settings in `SettingsDialog::searchEntries()`. **Whoever adds
  a setting adds a line there**, with the object name of its control; a test opens each of them.
- **Order:** a name that is the same, one that begins so, the same other name, words that begin so, then anything inside names and descriptions. Among equals,
  what can be used now comes first, then what the project has. The group with the best match is on top.
- Capitals and accents do not count, and every word that was typed has to be found.
- Choosing a tool goes to the workspace Model first, if another one is open. It never changes the project type.
- A tool, shelf or setting that does not exist yet is found, says so, and cannot be chosen. So a person learns that it is coming.
- The last five tools are kept in the settings of the computer, under "Recent".
- **Speed (R-TYPE-008.C2):** `openOver()` builds the list of everything that can be found once, and each key searches it again and fills the list; a key
  takes about 2 to 15 ms on a Mac, the first key of the window included. `itIsFast` waits until the window and the search are on the screen, because the
  window's first showing takes about 70 ms and comes before anybody can type; it then takes the best of three times per text, logs every time with
  `qInfo`, and checks itself against a search slowed by 110 ms on purpose.

A group "Help" is ready in `SearchEntry::Help`. It shows as soon as there are entries of that kind.

## Tests

| Program | What it covers |
|---|---|
| `project_files_test` | Saving, closing, opening, every Cancel, failing saves, read-only and newer files, restored projects |
| `start_screen_test` | Step 1 of the tutorials, units, names, keyboard, the last projects |
| `frame_texts_test` | What the hint bar, the properties and the bars say in each state, with the guided setting on and off, and which of tool, selection, sketch and view mode wins |
| `focus_order_test` | The order of Tab through the regions with no sketch, with a sketch, with the parameters panel, and after rules or groups of tools are added |
| `workspace_modes_test` | The registered modes: who wins, Esc, menu items, and what is left of a mode or of the list when the other is deleted first |
| `workspaces_test` | Places of the regions, rails, widths, tabs, shortcuts, the tree and the timeline; `wholeNamesWhileThereIsRoom`: every name whole on a tab bar as wide as it asks for, at 8 to 30 pt in steps of 0.1 pt, and the first letter and "…" at the least width (#189); `toolsOfModelGoThere`: every tool that is built, started in Assembly, Drawing, CAM and Print, goes to Model first, and Measure stays (R-TYPE-006 TC-4) |
| `tool_groups_test` | Headers with the pointer, keys and for screen readers, what shows in every width and with large text, the active tool, the member's choice, a group opened after "All crafts" (1280 to 1920 px, with and without pictures; also with wide letters). Runs a second time at 200% |
| `sketch_tools_test` | A selected finished sketch in every project type: Extrude, Revolve, Sweep and Loft are enabled, and Extrude starts on its material regions (#249) |
| `tool_bar_test` | The switcher, which tools show, the active tool, "More ▾"; sizes and drawn colours of the text in both themes, larger fonts. Runs a second time at 200% |
| `command_search_test` | Every tool by its name in every type, the order, the time, keys and focus, settings, windows and fonts of several sizes |
| `appearance_test` | Every built screen at each scale on a screen of 1280 × 800, changed live, up and down, and opened so: nothing cut off or overlapping, dialogs the same to the pixel; what scrolls, made larger and smaller to the same size, over a range of widths; the choices in the profile, damaged ones, the way back from 200 %, high contrast, less motion. Runs a second time with letters 30 % further apart, as other systems have wider ones, and the conflict card, the parameters panel and the start screen with letters twice as wide (`shell.three_screens_with_wider_letters`); the card is checked on its own there, without the sketch's hint bar |
| `outlines_test` | The edges of empty boxes and fields against the ground, on panels, lists, menus and the colour of the 3D view, in three themes, at 100 and 200 %, with and without the focus (R-APP-026 TC-6) |
| `rebuild_test` | The window during a rebuild, and what it says of a step that failed |
| `latest_job_test` | [Work beside the window](#state-and-threads): one hand-over on the window's thread, outdated and cancelled results dropped, a second start cancels the first, the destructor joins every thread |
| `status_bar_test` | What is selected, areas and lengths, the message and the time of a rebuild, shortened texts |

What the shell tests do alike lives in shared files, not in each test:

| File | What it does |
|---|---|
| `tests/shell/app_window.h` | `AppWindow`: the main window on a new project of a type, with tool sets, 1600 × 1000; `find()` and `shelves()`. `AppFont` makes the app's letters larger for one test and puts them back |
| `tests/shell/dialogs.h` | `dialogCame()` acts in the dialog that a step opens, closes it if it is still open, and says whether one came; `inTheDialog()` waits for a dialog that opens later; `pressInDialog()`; `Answers` presses the buttons of questions and cancels one that nobody expected, so a test fails instead of waiting |
| `tests/shell/waiting.h` | `settleLayout()` lets the layout settle, `windowHasKeys()` waits until a window has the keyboard, `rebuilt()` waits for a rebuild, `ghostsAnswered()` for the ghosts of the panels, `drawnAnew()` for a new picture of the view (#368) |
| `tests/shell/sketch_window.h` | `openSketchWindow()`: a window with a sketch of given shapes and rules, open in sketch mode, for the screens of sketch mode |
| `tests/shell/value_form.h` | A window with a value field, for the tests of such fields |
| `tests/shell/drawn_fixture.h` | `Drawn`: a window with an open sketch to draw in with the pointer and the keys; `rectangles()` for a large sketch |
| `tests/core/command_work.h` | `commands::Work`: a document that core tests give commands to as a member would |

The dialogs for files belong to the system, so a test replaces `askWhereToSave` and `askWhatToOpen`.

Things that cost time here: a `QTabBar` gives tabs without text an empty place; a card has to leave its parent before `deleteLater()`, or it
is still found for a moment; a `QScrollArea` takes the keyboard focus without showing it; a window with a project cannot be narrower than about 760 px;
a popup closes when another window opens, so `screens_test` puts its picture onto that of the window before anything else;
fonts differ in width between the systems, so a test of a layout tries a range of widths and larger fonts, not a few sizes that fit here.

## Known limits

- **Start screen:** the tutorial is shown but cannot be used; for the recent list, templates and samples see [their limits](start-screen.md#known-limits).
  "Open last autosave" is not offered for a damaged file (#348).
- **Regions with little in them:** the command search has no help topics and no library items (parts are found and [inserted](inserting-parts.md) in the [library](library.md)),
  the properties name only what is selected and what a sketch lies on, with a Name field for one part, sketch or step, and the hint bar has a few fixed sentences. The tree has no
  dragging. The timeline has no step pictures and no tool icons ([The history of a part](history.md#known-limits)).
- **Interface scale:** with "Show all tools" on, the names of groups are shortened at 200 % in a narrow window; the tooltip has the whole name.
- **Letters twice as wide:** the sketch's hint bar (SCR-SKETCH-01) loses words, and at 175 % the label of the left side of the split panel (SCR-MODEL-03).
- **Targets of 24 × 24 px (R-APP-026.C7):** dialogs have them. Smaller at 100 % are the name field and the units on the start screen (23 and 20 px high), the units
  in the status bar (22 px), the balls of the axis widget (16 and 10 px), and the rows of the tree, the library and lists.
- **Toolbar:** 24 tools have no picture yet and show the first letter of their name (the waiting list of `picture_toolbar_test`); the pictures are drawn by code (`pictures.cpp`, their shapes in `pictures_tools.cpp` and its neighbours), not rendered from sample models or kept as SVG files (R-TYPE-012 C2, C3); the sketch toolbar has no cards.
- **Printer and bed check** (SCR-SHELL-04.E5) is built ([Printers and the bed check](printers.md)); its "Orient" button is disabled ("Comes in a later version").
- **Some tools cannot be used yet.** Each comes with its own issue; until then "Show all tools" lists it as one that is coming.
- **At 200 % in a small window** the open properties panel covers the end of the hint row (queued, #377).
- **Settings, page Files:** the folder rows can stay too low after the scale is changed (queued, #366).
