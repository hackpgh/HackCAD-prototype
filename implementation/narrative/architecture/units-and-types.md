---
title: Units and project types
---

# Units and project types

How a project shows and reads lengths, what a project type is, where a space puts its own, and where the choices of a member are
kept. It realizes A-PROF-1 and part of A-DOC-1 and A-UI-1 as far as they are built, and implements R-APP-009, R-APP-010,
R-TYPE-001, R-TYPE-002, R-TYPE-007, R-TYPE-009 and the setting of R-VIEW-002.C2.

## Who does what

```mermaid
flowchart TD
  data["data/profiles/*.json<br/><small>built into the core</small>"] --> profiles["core/profiles.cpp"]
  space["‹space folder›/profiles/*.json"] -->|"2 s at most"| profiles
  profiles -->|hc_load_profiles| types["ProjectTypes<br/><small>reads beside the windows</small>"]
  settings["Settings<br/><small>settings.ini</small>"] -->|space folder| types
  store["ProfileStore<br/><small>‹profile folder›/hackcad-settings.json</small>"] <--> settings
  settings -->|navigation| viewport["Viewport"]
  dialog["SettingsDialog<br/><small>DLG-SHELL-03</small>"] --> settings
  types -->|"what is wrong"| dialog
  types --> project["Project"]
  change["TypeDialog<br/><small>DLG-SHELL-01</small>"] -->|set_type| project
  units["core/units.cpp"] -->|"hc_show_length, hc_read_length"| project
  project --> field["LengthField"]
  project --> status["StatusBar<br/><small>units, SCR-SHELL-04.E2</small>"]
  status -->|set_units| project
```

| File | What it does |
|---|---|
| `src/core/units.h` | From millimetres to text and back |
| `src/core/profiles.h` | Project types and tool sets: the built-in ones, changed and extended by a space's files |
| `data/` | `common_tools.json` with the tools of every type, `profiles/` with the four types and their own tools, `tool_sets.json`, and `catalogue.json` with every tool group and shelf this version knows |
| `cmake/HackCADData.cmake` | Builds these files and the schema into the core |
| `src/shell/project_types.h` | `ProjectTypes`: reads the types on a thread and keeps what was wrong; it also owns `SpaceApproval` |
| `src/shell/settings.h` | `Settings`: what a member or a computer chose |
| `src/shell/profile_store.h` | `ProfileStore`: the settings that go with a member, in a folder and in a copy |
| `src/shell/settings_dialog.h` | `SettingsDialog`: the pages Appearance (theme and [interface scale](window.md#interface-scale)), Navigation (the two styles, and the table "Mouse and trackpad": left drag, Option (Alt) + left drag, Shift + left drag, the scrolling rows and the pinch), Learning and Files so far. The page Files also has the switch "Ask for approval" of the space library ([The switch in Settings](space-library.md#the-switch-in-settings)). It opens as high as its highest page needs, and scrolls where the screen is smaller |
| `src/shell/type_dialog.h` | `TypeDialog` and `changeType()`: another type or other tool sets for the open project |
| `src/shell/length_field.h` | `LengthField`: the field for a length |

## Lengths

Every length is kept in millimetres as a 64-bit number. The units of a project only decide on its text, so changing them cannot
change a length. `set_units` is a command like any other and can be undone.

| Units | 25 mm shows as | Places |
|---|---|---|
| `in_fractions` | `31/32`, rounded | nearest 1/32, reduced |
| `in_decimals` | `0.984`, rounded | always 3 |
| `mm` | `25` | at most 2, machining 3 |

A text is rounded when reading it back gives another length, by more than a millionth of a micrometre.

`read_length()` takes `25`, `2.5 cm`, `0,75"`, `1-3/8`, `1 3/8 in` and `1'`, with a point or a comma. A number alone is in the units
of the project. For anything else it quotes what it could not read. A formula such as `2*w` is told apart, with the status
`HC_FORMULA`; formulas are read by the [parameter engine](parameters.md). Nothing here asks the system for its language.

**LengthField** remembers the length and the text it showed. Only a text that somebody changed is read, so leaving the field never
writes a rounded number back. A wrong text stays, the field turns amber and says why, and the length stays as it was. Escape brings
the old text back.

## Project types

A type is data: name, line of description, start templates, units, tool groups, shelves, tool sets, drawing template and exports. The
schema has it as `profile`.

A space puts its files into `profiles` in its space folder:

`{"id":"jewelry","name":"Jewelry","basedOn":"print3d","shelves":["hardware"]}`

- A file with the ID of a built-in type replaces only the keys it has.
- A file with a new ID adds a type. It needs `basedOn`, and takes what it leaves out from that type as the app ships it.
- A faulty file is ignored as a whole, and page Files of the settings says which and why.
- A tool group or shelf that is not in `catalogue.json` is left out and logged once. **Whoever builds a new tool group or shelf adds
  its ID there.**
- A shared drive may not answer. The core reads it on a thread, waits 2 seconds and goes on with the built-in types. `ProjectTypes` does
  that away from the windows, so nothing freezes meanwhile.

A project keeps the ID of its type and the built-in type that one is based on. `hc_get_project` gives both: when `used_type` differs
from `type`, this computer does not know the type and opens the project as the built-in one. Saving keeps the original ID, and the app says so once when the
project opens. The [start screen](window.md) chooses the type, the units and the tool sets of a new project, which are stored with it.

### Changing the type of a project

The menu of the project type in the window and Project ▸ Tool sets do it, or the dialog for both at once. All of them go through `changeType()`, which sends one
command, `set_type`, and nothing when there is no difference. The core changes `type`, `basedOn` and `toolSets` and reports them as settings, so the
toolbar, the library and the tabs follow the event, and Undo is like any other.

- Units, parts and features stay: a woodworking project that becomes a 3D print keeps its inches, and every body the way it is [made](processes.md).
- A set that the new type has by itself is left out of the project's own, and is not there again when the type changes back.
- A project whose type is unknown here shows as the built-in one. Changing only its tool sets keeps its own type.

## Settings

`settings.ini` is in the app's configuration folder; only `main.cpp` names it. It also has what the [window](window.md) remembers: its
place, the widths of its panels and the last ten projects. A choice is written when it is made, and its signal
reaches the windows at once. File ▸ Settings… opens the dialog; on macOS it is in the app menu.

### The profile of a member

Theme, interface scale, guided mode, "Show all tools", the [groups of the toolbar that are shrunk](window.md#groups-that-shrink), the navigation and whether the [ground grid](viewport.md#the-ground-grid) shows belong to the member. `ProfileStore` keeps them in `hackcad-settings.json` in the profile folder that page Files
names, each with the time of its last change:

`{"schema":1,"settings":{"guided":{"value":false,"changed":1797206400000}}}`

Without a folder they are in the app's configuration folder only.

```mermaid
flowchart TD
  set["A setting is changed"] --> copy["Copy on this computer<br/><small>at once</small>"]
  copy --> job["Read the folder, merge, write it<br/><small>on a thread</small>"]
  job -->|answers| merged["Of each setting the last change counts<br/><small>in the file, the copy and the windows</small>"]
  job -->|"away, or silent for 2 s"| away["Page Files says so<br/><small>the copy goes on</small>"]
  away -->|"every 10 s"| job
```

- **To add a setting of a member:** give `Settings` a function that reads `m_profile.value("name", otherwise)` and one that calls `m_profile.set()`.
  `set()` also keeps names that this version does not know.
- Each folder has a copy of its own, so two members who share a computer do not get each other's settings. The first folder that is chosen takes along what was
  set before, unless it has something itself.
- A file that cannot be read is renamed to `hackcad-settings.json.damaged`. One from a newer version is read and never written.
- "Last" goes by the clocks of the computers. A change made here is always later than the one it replaces, even if the other clock was ahead.

**Guided mode** only adds explanations, today the sentences in the hint bar. It must not reach the core: commands and results are the same with and without it.

A test makes `Settings` without a file name, or with one in a temporary folder.

## Tests

| Test | What it covers |
|---|---|
| `units_test.cpp` | Texts for lengths, reading them, switching back and forth |
| `profiles_test.cpp` | The shipped types, a space's files, faulty ones, a folder that is gone or does not answer |
| `length_field_test` | The field, the hover, and the units in the status bar |
| `type_change_test` | Type and tool sets from every place, undo, "Show all tools", missing types, the dialog with larger letters |
| `member_profile_test` | Two members on one computer, a folder that is away or does not answer, damaged and newer files, guided mode |
| `settings_test` | Settings in a file, the dialog, and the space folder |

## Known limits

- **`LengthField` is used by no screen.** Sizes of a model are typed in a `ValueField` ([Parameters and formulas](parameters.md#the-value-field)), which takes
  formulas and gives the other unit under the pointer. `LengthField` is for lengths that are no part of a model.
- **Things made with a tool set** cannot be opened for editing after the set is gone, because nothing can be made with one yet (R-TYPE-007.C5).
- **The settings have five of six pages** (Tester reports is in [Tester reports](reports.md)). On the page Appearance the [scale](window.md#interface-scale) and the theme can be chosen; "Language" shows English and cannot be
  changed, because there is no translation yet; the command search finds it and says the same. Page Learning has only
  guided mode.
- **Guided mode** does not yet change the toolbar's pictures or how dimensions look, and no hint can be dismissed (R-TYPE-009.C6).
