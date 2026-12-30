---
title: Printers and the bed check
---

# Printers and the bed check

How a 3D print project gets its printer, where the printer profiles and their clearances live, and how the status bar tells whether
every body fits on the bed, as the code on `main` is built (#48). It implements R-PRT-001 (printer profiles, the two that ship, the
choice in the project), R-PRT-002 (clearances by name, edited as the member's own copy) and R-PRT-003 (the bed check), on the dialog
DLG-PRINT-01 and the part E5 of the status bar SCR-SHELL-04. The profiles are the work of A-PROF-1, the check of A-PRT-1, and a profile is M-PRT-1.

## From the files to the project

```mermaid
flowchart TD
  shipped["data/printers/*.json<br/><small>Prusa MK4, Bambu P1S + AMS</small>"] --> load["core::load_printers()<br/><small>printers.cpp</small>"]
  space["space folder/printers/*.json"] --> load
  member["member's profile folder/printers/*.json"] --> load
  load -->|"hc_load_printers, hc_printers_text"| profiles["PrinterProfiles<br/><small>src/shell/printer_profiles.cpp</small>"]
  profiles --> dialog["PrinterDialog<br/><small>DLG-PRINT-01</small>"]
  dialog -->|"Save to my printers: hc_save_printer"| member
  dialog -->|"Use this printer: set_printer"| doc["core::Document<br/><small>the printer's ID, name, bed and gaps</small>"]
  doc --> names["printer.slip … in formulas<br/><small>params/names.cpp</small>"]
  doc --> check["view bed_check<br/><small>core/print/bed_check.cpp</small>"]
  check --> line["BedLine<br/><small>status bar E5, red outlines</small>"]
```

Profiles are read in three layers: those that ship with HackCAD, then `printers` of the space folder, then `printers` of the member's
profile folder (of the app's folder on this computer while the member has none). A file with the ID of an earlier one takes its place,
which is how the member's copy of a shipped printer replaces it in their list (R-PRT-001 C7). Each folder has two seconds to answer, as
the other profiles do (`core/profiles.cpp`, which `read_json_files()` and `read_in_time()` share with the project types). A faulty file
is skipped and named with its field.

`set_printer` copies the printer into the document — its ID, name, build volume, nozzle and gaps — so a project opens alike on a
computer without that profile, and choosing one is one step of undo. The dialog does not send it when the same printer is chosen again.

## Clearances

Each printer has five gaps, `press`, `slip`, `run`, `hinge` and `clear`, each with its value, where it comes from (`default`, `edited`
or `Test fit`) and the day of the last two. `with_clearances()` changes the gaps given, refuses one outside 0 to 2 mm with "Enter a gap
between 0 and 2 mm" (`gap_problem()`), marks the changed ones `edited` with the day, and makes the result the member's
(`owner: member`, file `<id>.json`). `save_printer()` writes it to `printers/<id>.json` of the member's folder; the shipped file and
the space's file stay as they were. When the project uses that printer, the dialog sends `set_printer` again with the saved gaps, so the
formulas follow.

Because the copy is a whole profile with the same ID, R-FEAT-025 C5 ("Save for this project only", #297) can follow by keeping such a
profile in the project instead of the member's folder: `PrinterProfiles::Printer` gives each printer's `owner` and its `source`, the
JSON that `set_printer` takes.

The files name the source of every number in words a maker can read, as the dialog shows them. What stands behind them:

| Number | Source |
|---|---|
| Prusa MK4: bed 250 × 210 | SRC-25#p6 |
| Prusa MK4: height, nozzle; Bambu P1S + AMS: build volume, nozzle | the maker's specification, to be checked before release (R-PRT-001 TC-M1) |
| Slots, 1 and 4 | SRC-24#p22 |
| Gaps: slip 0.2 | SRC-19#p15, SRC-27#p7 |
| Gaps: clear 0.25, hinge 0.4, press 0.05 | SRC-25#p7, SRC-24#p9, SRC-27#p15 |
| Gap: run 0.22 | assumed (R-PRT-002) |

## The bed check

`print::check_bed()` (the view `bed_check`, module `print`) takes the bounding box of every body (`kernel::bounding_box()`), as it is
modelled and turned a quarter turn about Z, and compares it with the build volume; 0.01 mm over still fits, and the excess is rounded
to hundredths. A body that does not fit gives each axis and its excess, and `fitsIfTurned` when one of the six axis-aligned orientations
would do. Without a printer the view says "Pick a printer to check the bed" and lists no body.

`BedLine` (`src/shell/bed_line.cpp`) is a `ViewLayer` and a `WorkspaceMode` without a tool. It asks for the view once for each row of
changes (a single-shot timer on `opened`, `changed`, `bodiesChanged` and `rebuildMoved`) and not while a rebuild runs, when the bodies
are not those of the model yet. It writes:

- "✓ fits the Prusa MK4 (250 × 210)" in green (`rightColour()` of `theme.h`);
- "⚠ Baseplate is 44 mm too wide" in red, with " · fits if turned" and " · 2 more do not fit" where they apply, the buttons "Split for
  printing" (selects the first body that does not fit and starts the Split tool) and "Orient" (goes to the Print tab and opens [Orient](print-preparation.md) for that body, since #50),
  and a red outline over every such body (`Rank::BedCheck`);
- the core's message when there is no printer. A click on the line opens the picker, as "Printer" in command search does.

The part is shown only in 3D print projects, on the Model and Print tabs. It reaches the status bar through
`WorkspaceMode::statusPart()`: `StartWindow` adds the part of every mode with `StatusBar::addPart()`, so the window knows nothing of
printers. `ModeHost` carries the project types and the workspace switch for it.

## In the code

| File | What it does |
|---|---|
| `data/printers/prusa-mk4.json`, `bambu-p1s-ams.json` | The shipped profiles, with a source for every number |
| `src/core/printers.h`, `printers.cpp` | `load_printers()`, `make_printers()`, `builtin_printers()`, `find_printer()`, `with_clearances()`, `save_printer()`, `gap_problem()`, `preset()` (Tight → press, Normal → slip, Loose → hinge), `source_json()` |
| `src/core/profile_layers.h` | How the files of a layer go into the list, shared with the saws and the [cutting profiles](cutting.md) |
| `src/core/hc_printers.cpp` | `hc_load_printers`, `hc_printers_text`, `hc_free_printers`, `hc_save_printer`, declared in `include/hackcad/hc_library.h` |
| `src/core/print/bed_check.h`, `bed_check.cpp` | `check_bed()` and the view `bed_check` |
| `src/core/kernel/solid.cpp` | `kernel::bounding_box()` of a shape |
| `src/shell/printer_profiles.h`, `.cpp` | `PrinterProfiles`: the profiles of the settings' folders as the window shows them; `save()`; the texts "250 × 210 × 220 mm" and "4 slots" |
| `src/shell/printer_dialog.h`, `.cpp` | `PrinterDialog`, DLG-PRINT-01: cards, details, the five gaps, Edit clearances and Save to my printers, Use this printer; `printerOf()`. Cards and details scroll as one, and the dialog grows (`makeRoom()`) when the fields or the reason under them come in |
| `src/shell/bed_line.h`, `.cpp` | `BedLine`: SCR-SHELL-04.E5, the outlines and the command search entry "Printer" |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/printers_test.cpp` | The shipped numbers (R-PRT-001 TC-1), broken files named and skipped (TC-2), the layers (TC-4); default gaps and presets (R-PRT-002 TC-1), formulas following the printer (TC-2), no printer (TC-3), an edit that makes the member's copy (core of TC-4), the C interface |
| `tests/core/bed_check_test.cpp` | The limits of the MK4 (R-PRT-003 TC-1), no printer (TC-3), the bodies of a project |
| `tests/shell/printer_test.cpp` | The cards, choosing the MK4, undo, save and open (R-PRT-001 TC-3); 2.5 refused and 0.15 saved as the member's (R-PRT-002 TC-4); the line, the buttons and the outline following `plate_x` (R-PRT-003 TC-2); Split on the Print tab goes to Model with that body |
| `tests/core/examples/print.h` | The view in the examples of the schema test |

## Known limits

- **The bed check uses the bodies as modelled.** It counts the printed bodies (#50) but not their chosen orientation; packing does
  (R-PRT-008 C5, [print preparation](print-preparation.md)).
- **No printer chip** on the Print tab (SCR-PRINT-01.E1); the picker opens from the status bar and command search.
- **One picture** for every printer card; the mockup's pictures of a bed slinger and an enclosed printer are not drawn yet.
- **No "Save for this project only"** for a shared profile (R-FEAT-025 C5, #297).
- R-PRT-001 TC-M1 (the profiles against the real printers) is a manual test at the space.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-20 | The page: printer profiles, clearances and the bed check (#48) |
| 2 | 2026-12-23 | Orient works; only printed bodies are checked (#50) |
| 3 | 2026-12-25 | The printer functions are declared in `hc_library.h` (#355) |
| 4 | 2026-12-26 | Which bodies are checked comes from the rule in [How each body is made](processes.md) (#74) |
| 5 | 2026-12-27 | The printer files are loaded by the loader that all profile files with an ID share (#373) |
| 6 | 2026-12-30 | The entity that a printer profile is (audit, #402) |
