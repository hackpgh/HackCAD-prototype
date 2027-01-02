---
title: Inserting library parts
---

# Inserting library parts

How a part of the [library](library.md) comes into a project, as the code on `main` is built (#56, #65, #66): as a Reference, a Part or a
Footprint (R-LIB-004), joined to the holes of a face (R-LIB-005) and cutting what it needs into its host (R-LIB-006), also at every copy (R-LIB-015). The screen is
SCR-LIB-02: the details page of the Library rail (SCR-LIB-01 E4), the drag into the view and the chip in the tree. Machines come
with the box in which they move (R-LIB-012), and the holes of a Footprint are shown before they are cut (R-LIB-013). The rule UXR-LIB-002 keeps the mode in sight.
The work is that of A-LIB-1, A-DOC-1 and A-EVAL-1.

## From the rail to the model

```mermaid
flowchart TD
  details["LibraryDetails<br/><small>size, settings, Insert as, Insert</small>"] -->|"insertWanted"| insert["LibraryInsert<br/><small>src/shell/library_insert.cpp</small>"]
  insert -->|"insert_part: the part's file, as, size, settings"| command["library_commands::insert_part()<br/><small>one step of undo</small>"]
  command -->|"library::keep()"| kept["Model.library<br/><small>the file, as it was read</small>"]
  command --> step["feature library_part<br/><small>part, size, as, at, move, joint, set.&lt;setting&gt;</small>"]
  command --> foot["feature footprint in each host<br/><small>as Footprint, when joined</small>"]
  step --> eval["eval::model_library::library_part()"]
  foot --> cut["eval::model_footprints::footprint()"]
  rail["LibraryDrag<br/><small>a card or the picture of the details</small>"] -->|"dropped on the view"| placing["LibraryPlacing<br/><small>src/shell/library_placing.cpp</small>"]
  placing -->|"while it moves: preview of insert_part"| ghost["PreviewGhost<br/><small>red: what is cut away</small>"]
  placing -->|"Enter: insert_part with at and joint"| command
  tree["ModelTree: the chip of the row, Insert as"] -->|"edit_part: as"| edit["library_commands::edit_part()"]
```

## The commands

`insert_part` (`src/core/library/insert_commands.cpp`) reads the file it is given as a part of the project (`library::read_part`,
so nothing in it is run), keeps it with `library::keep()` (R-LIB-001 C6) and adds one step `library_part`, all as one step of undo
(R-LIB-004 C1). Where it goes: into the part of the body it is joined to, into the part `into` names, or else into a new part named
after it, at the origin (what Insert in the rail does). Its mode is the one given, or `library::preset_mode()`: the one the part
names, else Footprint when it has a footprint, else Part (C4). Its settings are formulas, so a parameter of the project can drive one
(C5); a setting the part does not leave open (`library::is_locked()`) is refused with its name.

`edit_part` changes the mode, the size, the settings, the place, the joint or the bodies its footprint cuts into. Every change that
gives the part a footprint or takes it away adds or removes the steps `footprint` in the same step of undo (C3). `joint: null` makes
the part free where it is.

Deleting a `library_part` step deletes its footprints with it (`project_commands.cpp`).

## What each mode reaches (R-LIB-004 C2)

| Mode | Model | Parts list | Exports |
|---|---|---|---|
| Reference | a body drawn grey and see-through, with the padlock of a reference (as an import, [Import](import.md)) | no | no |
| Part | a body of its own | yes | yes, unless the part is bought |
| Footprint | a body, and the cut in its host | yes | no |
| Part + mount | a body, and in its host the holes and what holds the part | yes | no |

A body is left out of exports and of print checks through `eval::model_imports::is_left_out()`, which now knows library parts as well
as imported references; `exchange::left_out()` names them. The view `parts_list`, the [bill of materials](bill-of-materials.md), counts the inserted parts in Part and Footprint mode
with every copy (R-LIB-015 C3), by part, size, process and the settings that shape the part (below); `inserted_parts` lists every inserted part with its mode, size, settings, place, joint and footprints.

### What makes a line of its own (R-LIB-015 C6, C7)

Two rails of one size with 300 and 500 mm are two lines. A line stands for one part, size and process with equal values of the
settings that change the part itself:

- `library::shape_values_of()` gives those settings with their values: the ones that a step of the part's own file uses, directly, through
  another setting or through one that counts what fits. In the built-in library that is the length (`length`, `L`) and the `bore`
  of pulleys and idlers. `depth`, how deep the screws go into the host, is used by the footprint only and never separates lines.
- Values are compared, not texts: 300 mm, 30 cm and a parameter worth 300 mm are one line. Less than 0.01 mm (or degrees) apart is equal.
- A line has `length` when the part is cut to length, and `settings` with the values that were changed from the size.
- When the values cannot be worked out, only parts with the same settings text are counted together.

The settings come from `eval::model_library::settings_of()`, which holds for copies and unlinked mirrors too. The cut list, the
plan set and the exports measure the bodies and do not read these settings.

## Joints (R-LIB-005)

The view `part_matches` (`src/core/library/matches.cpp`) takes the part, its size and a point on a flat face, and gives the joints
it may make, best first: each round piece of the footprint in each round hole of the face near the point, turned by quarter turns
about the face's normal; a joint counts the pieces that then sit in a hole of their size (C1, C2). The last proposal seats the part
on the face where it was dropped, in no hole.

A joint is kept by names (C6): the `body`, the flat `face` and the round `hole` by their persistent names, the part's `connector`
and the piece `cut` whose axis is the hole's. The step works the place out again on every rebuild with `onto_face()`, so the part
follows its hole when the host changes; `move` adds a typed offset to that place (C7, through the command).

## Footprints (R-LIB-006)

A part in Footprint mode that is joined gets one step `footprint` in each body it cuts into, named "Footprint · &lt;part&gt;" (C1);
without `bodies`, that is the body it sits on only (C6). `eval::model_footprints::footprint()` makes each piece with
`library::cuts_of()`, widened or narrowed by the gap of its fit for the host's printer or machine (`clearance`, `running`, `slip`,
`press`: C4), and:

- leaves out a round piece where the host has a hole already, at the same place and as large or larger (C2);
- cuts the rest, so the cut moves and goes with the part (C3);
- counts a piece that meets no material, says "2 holes miss the part." on the step, and keeps the part (C7).

The T-track of the built-in library (`t-track`, R-LIB-006 C5) has the length `L` open and the rest locked; its footprint is a slot
of the track's width and depth, with the slot's centre line as its connector, and the pilot holes of its screws.

### A part with its mount

A part file can have a `mount` (R-ASM-007, M-LIB-1 F16): shapes that are added to the host to hold the part, such as the walls of a clip, and shapes that trim them. Such a part has a fourth mode,
**Part + mount**. The holes of its footprint and its mount are then one step in the host, named after the mount, which can be changed, moved, switched off and deleted like any other.

- The mount follows the part when it moves or gets another size.
- When the part is deleted, the mount is switched off and says "The part that … belongs to was deleted.", with an offer to delete it. It cannot be switched on again without the part.
- When the mount no longer stands on the body with all of its foot, or a hole no longer meets the body, the step fails and says so.
- `mount: true` marks the step `footprint`; `eval::model_footprints` makes it.

The first part with a mount is the gear motor N20 ([Library](library.md#motion-and-profiles-r-lib-014)).

### Copies (R-LIB-015)

A pattern or a mirror of an inserted part repeats its holes. The body of a library part keeps where each of its copies stands
(`Copy` in `src/core/eval/cache.h`), also through a pattern of a pattern and a mirror. For each pattern or mirror of a part with
a footprint, the plan adds a step `footprint_copies` to the bodies of the same part of the project; it has no row in the history.

- The host that people chose is cut at every copy (C1); any other body is cut by the copies that touch it (C2).
- Nothing is stored for a copy: another count or spacing moves, adds and removes the cuts with the copies, and a copy that is switched
  off (`skip`) has no hole and is not counted (C4).
- The holes are named by the pattern's step and the copy, as the faces of a pattern are ([Naming](naming.md)).
- A mirrored part whose **Keep linked** is switched off keeps its holes and its line in the parts list (C5). The mirror then keeps, beside its shape,
  what it is a copy of, in `frozenPart`: the part with its size, settings, mode and process, the bodies it cuts, and where its copies stand
  (`src/core/eval/model_kept_parts.h`). It needs nothing of the original any more, so it stays as it is when the original moves, changes its
  mode or is deleted. Its holes go when the copy is deleted. A pattern or mirror of it cuts and counts as one of any other inserted part.

### How a part is made (R-LIB-014 C4)

An inserted part starts with the process of its file (`cut` or bought) rather than the project's; `set_process` changes it for a body
([How each body is made](processes.md)), and the parts list follows.

## Dragging a part into the view (R-LIB-013)

`LibraryDrag` (`src/shell/library_drag.cpp`) starts a drag from a card of the rail and from the picture of the details. It carries the
part, its size, its mode and its settings, and is taken only by the same running HackCAD. `LibraryPlacing`
(`src/shell/library_placing.cpp`) has the part from there on:

- **Where it stands:** on a flat face under the pointer, turned the shortest way so that its up is the face's normal, with its seat
  on the face, which is what the core does when it is joined. Beside the model it stands on the ground plane (S1), free. On a
  round face, or one of a mesh, it is free too.
- **The ghost of the cut** (E5): for a Footprint on a face, each movement asks for a preview of `insert_part`; a newer one replaces one
  that is still running, so the document is not touched. `changed_feature()` (`src/core/eval/preview.cpp`) takes the new `footprint` step
  rather than the part itself, so the ghost is what the host loses. `PreviewGhost::showCutsRed()` draws it red, and the renderer's
  `Layer::through` lets its surfaces be seen through the host. In the test the slowest of 20 movements took 33 ms (C2: 100 ms).
- **After the drop** the part waits: a click moves it, Enter adds it as one step of undo, Esc takes it off the face, and a second Esc
  removes it (I2). Holes that miss the host are said in the hint, and Enter still works (S3). A tool that starts, another project or
  a tab other than Model ends it.

## Machines and where they move (R-LIB-012)

A part file with a `machine` (M-LIB-1 F13: the `travel` from and to on each axis, and the `feet`) is a machine. It is on the shelf
Machines and is a Reference only: `insert_part` and `edit_part` refuse another mode, and the details and the menu offer no other.

The view `machine_travel` (`src/core/library/machines.cpp`) gives, for each machine in the project, the eight corners of its travel box
where the machine stands, its feet, and the bodies that reach into the box. References are not counted. It is worked out on a thread of its own.
`TravelEnvelope` (`src/shell/travel_envelope.cpp`) draws the box on the Model tab, see-through with dashed edges that show through the model;
it turns amber with "In the travel box: …" when something is in it. **Travel envelope** in the machine's menu in the tree hides it, until the
project is closed.

The Shapeoko 3 XL (`data/library/shapeoko-3-xl.json`, made by `library_maker` from `tests/core/library/recipes.cpp`):

| Measure | Value | From |
|---|---|---|
| Outside | 1143 × 609.6 × 406.4 mm (45 × 24 × 16 in) | The maker's product page, [archived 2020-01-08](https://web.archive.org/web/20200108054859/https://carbide3d.com/shapeoko/) (checked 2026-12-25) |
| Bed | 1041.4 × 580 mm | The maker's wasteboard drawing S3XLWB of 2016-03-10 (checked 2026-12-25) |
| Travel | 812 × 406 × 76 mm | R-CAM-004 C6. The maker's page says a cutting area of 33 × 16 in, which is 838 × 406 mm |
| Feet, height of the bed, place of the travel above it | see the file | Estimates; the part's source says so |

## In the window

- **Insert as** (SCR-LIB-02 E3): a list in the rail's details, preset to the part's mode, with one line under it that says what
  the mode does and whether the part is in the parts list and in exports (UXR-LIB-002 C3), and **Insert** (enabled when a project
  is open).
- **Settings** (E2): the open settings of the chosen size are fields; the others are shown with a padlock and "Locked: the part
  keeps this setting as it is".
- **The tree** (E8, S5, UXR-LIB-002 C1): an inserted part's row has a chip at the right of its name, "Part", "Footprint" or
  "Reference", with "· free" when it has no joint. A click on it, or Insert as in the row's right-click menu, changes the mode, one step of
  undo; each entry says what it does: "Reference · not in the parts list, not exported" (R-LIB-013 C4). A reference keeps the padlock and the tooltip of a
  reference, and Move… opens the same dialog as an imported reference, which sends `edit_part` with `at`.

## In the code

| File | What it does |
|---|---|
| `src/core/library/insert_commands.h`, `.cpp` | The module `library`: `insert_part`, `edit_part`, the views `inserted_parts`, `part_matches`; the [parts list](bill-of-materials.md) is in `parts_list.h` |
| `src/core/library/matches.cpp` | `read_part_matches()`: the joints, best first |
| `src/core/library/build.h`, `.cpp` | `model_of()`, `shape_values_of()`, `cuts_of()`, `preset_mode()`, `is_locked()`, `keep()` |
| `src/core/eval/model_library.h`, `.cpp` | The step `library_part`: its settings, its place |
| `src/core/eval/model_footprints.h`, `.cpp` | The steps `footprint` and `footprint_copies`, the count of copies |
| `src/core/eval/model_kept_parts.h`, `.cpp` | What a mirror keeps of a library part when Keep linked is switched off, written and read back |
| `src/shell/library_details.h`, `.cpp` | `LibraryDetails`: settings with padlocks, Insert as and its line, Insert |
| `src/shell/library_insert.h`, `.cpp` | `LibraryInsert`: Insert and the tree's Insert as as commands, the modes shown in the tree |
| `src/shell/model_tree.h`, `model_tree_modes.cpp` | `showInserted()`, the Insert as menu |
| `src/core/library/machines.h`, `.cpp` | The view `machine_travel`: the travel boxes, the feet, and what reaches in |
| `src/shell/library_drag.h`, `.cpp` | `LibraryDrag`: a part dragged out of the rail |
| `src/shell/library_placing.h`, `.cpp` | `LibraryPlacing`: the part in the view until Enter or Esc, with its ghost cut |
| `src/shell/travel_envelope.h`, `.cpp` | `TravelEnvelope`: where machines move |
| `src/shell/imported_bodies.h`, `.cpp` | References inserted from the library, beside imported ones |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/library/insert_test.cpp` | Each mode in the list and the files (R-LIB-004 TC-1), the mode changed and undone (TC-2), settings by a parameter and a locked one refused (TC-3), the ranking (R-LIB-005 TC-1), a joined part follows its hole (TC-3), holes not cut twice (R-LIB-006 TC-1), the T-track let in with the slip fit (TC-2), a magnet pocket with the press fit (TC-3) |
| `tests/core/library/mount_test.cpp` | A mount as one step, moved with its part, switched off without it, and why it fails (R-ASM-007 TC-1 to TC-3) |
| `tests/core/library/copies_test.cpp` | Magnets under two feet by a pattern of a pattern (R-LIB-015 TC-2), mirrors, a footprint added after the pattern, another count and spacing, a copy switched off; Keep linked switched off, with the original moved, the project saved and opened, the copy deleted and all undone (TC-3), without the original, and with patterns and mirrors before and after; lines of the parts list by length, also for copies and against the cut list, and what a line says was changed (TC-4) |
| `tests/core/library/motion_test.cpp` | The wheels of a carriage and their number (R-LIB-015 TC-1) |
| `tests/shell/library_insert_test.cpp` | The preset mode and its line, settings with padlocks, Insert as one step with the chosen settings, the tree's mode and its menu |
| `tests/core/library/machines_test.cpp` | The Shapeoko as a Reference only and its travel box (R-LIB-012 TC-1), a post that is too high (TC-2) |
| `tests/shell/library_placing_test.cpp` | The ghost cut over 20 movements and Esc twice (R-LIB-013 TC-1), the three chips and the way back to Reference (TC-2), the dashed box on and off (R-LIB-012 TC-1), Enter, Esc, the ground plane, what ends a drag |
| `tests/core/examples/library.h`, `tests/core/walks/library.h` | The commands there and back, and in the random walk |
| `tests/naming/names_test.cpp`, `tests/naming/gaps.txt` | A library part and its footprint name every face (R-HIST-004 TC-5); these step types and `footprint_copies` are listed as not yet in the naming corpus |
| `tests/shell/screens/lib_rail.cpp` | SCR-LIB-02 for the screens check: the details of a socket head cap screw, preset to Footprint, with its line (E3) |

## Known limits

- **One place, no proposals** (#331): a dragged part is seated on the face under the pointer, never in a hole. The live snap (R-LIB-005
  C3), the proposal chip with Tab (C4, C5, SCR-LIB-02 E6, A1), the snap marks (E4) and the matched colours (S2) are not built. The
  joints are there in the core (`part_matches`, `edit_part` with `joint`).
- **Holes in** (E7, R-LIB-006 C6; #331): the bodies a footprint cuts into are chosen with `edit_part` `bodies` only; the panel has no list
  of hosts yet.
- **Typed X, Y and Z** (R-LIB-005 C7; #331): only for a part inserted as Reference, through Move…; the arrow keys do not move a part.
- **Machines of the space's profile** (R-LIB-012 C1): there are no machine profiles yet (#90), so the shelf has the library's machines only.
- **A mesh around the whole travel box**, with no triangle in it, is not reported as reaching in.
- **Travel envelope on or off** is not kept with the project: it is on again when the project is opened.
- **The first size shown** is the middle one, not the most used in the space (E1).
- **A copy unlinked before 2026-12-30** has no holes and is not counted, because the project did not keep what it was. Undo, or delete the copy and mirror the part again.
- **An unlinked copy and a newer version of its part:** after the update its holes are those of the new version, while its shape stays the old one.
- **A footprint that is switched off** when Keep linked is switched off stays off for the copy.
- **A size and a changed length are two lines:** a part of one size that is changed to the measures of another size is not counted with that size.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-23 | The page: the commands, the modes, joints, footprints and the window (#56) |
| 2 | 2026-12-25 | Dragging into the view with the ghost cut, the chip with its menu, machines with their travel box, the Shapeoko 3 XL (#65) |
| 3 | 2026-12-25 | The holes of copies, the parts list by settings and process with copies, the process from the part (#66) |
| 4 | 2026-12-25 | Site audit #354: the unlinked mirror is a queued fix (#347) |
| 5 | 2026-12-28 | Part + mount (#103) |
| 6 | 2026-12-30 | A mirrored part keeps its holes and its count when Keep linked is switched off (#347) |
| 7 | 2026-12-30 | Two lengths of a part are two lines of the parts list (#409) |
| 8 | 2026-12-30 | The parts list has a file, a page and a dialog (#104) |
