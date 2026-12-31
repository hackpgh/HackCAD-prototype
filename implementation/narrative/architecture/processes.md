---
title: How each body is made
---

# How each body is made

Every body has one process: print, cut, laser, cnc, cast, bought or ref. This page says where it comes from, where it is shown and
changed, which outputs look at it, and how a project is exported process by process, as the code on `main` is built (#74). It implements
R-FAB-001, R-FAB-003 and the parts of R-FAB-002 whose outputs exist, on the screen SCR-WOOD-09 and the dialog that belongs to it. The process
is kept by A-DOC-1, the print outputs are A-PRT-1's, the export by process A-XCH-1's and what the window shows A-UI-1's.

## What a member can do

- **See it.** Each body in the model tree has a chip: a picture and a word, in a colour of its own. The chip also stands in the
  properties of a selected body.
- **Change it.** A click on the chip, or Process in the menu of the row, offers all seven. When the body is one of several selected
  ones, the choice counts for all of them, as one step of Undo.
- **List one kind.** The list over the tree shows only the printed bodies, or only the cut ones, with a line that says so and **Show all**.
- **Export by process…** in the File menu and the command search writes one folder for each process with the files that belong there. The dialog
  shows every group with its bodies and its files first, and says why a group cannot be written.

## Where a process comes from

`print::process_of()` answers for a body, in this order:

1. A reference is `ref` and a footprint `bought`. These are fixed: the menu is grey and says so, and **Insert as** changes them.
2. What a member chose (`set_process`), kept in `print_setup.bodies` of the document.
3. For a piece of a split, a copy or a mirror: that of the body it came from.
4. For a library part: that of its entry. An entry that names no process is bought, except a member's own part, which goes on to 5.
5. That of the project type: `cut` for woodworking, `cnc` for machining, else `print`.

Only what differs from 3 to 5 is written, so old projects open unchanged. Changing the project type would change answer 5 under bodies that
are there, so `set_type` first writes down the process of each of them (`keep_processes()`). `set_process` does the same for the pieces and
copies of the body that is changed, so that they keep theirs.

## Which bodies count

`print::counts(process, output)` is the one rule, and `print::bodies_for(model, output)` gives the bodies. Every output asks it.

| Output | Bodies | Asked today by |
|---|---|---|
| `files` | all but ref and bought | STL, STEP, 3MF, DXF, SVG, by process |
| `cut_lists` | cut | the [cut list, the lumber order and the sheet layout](cut-list.md), and the part pages of the [plans](plans.md) |
| `plates` | print | the plates, packing, the bed check, the filament slots with their grams |
| `checks` | all | the [test fit](test-fit.md), which also shows a part that runs into a reference body |
| `parts_list` | all but ref | the [bill of materials](bill-of-materials.md) |

One body picked by hand can be exported whatever its process. Of several, those that are not made are left out.

## Export by process

```mermaid
flowchart TD
  menu["File: Export by process...<br/><small>export_mode</small>"] -->|"hc_take_process_export"| take["take_by_process()<br/><small>groups of bodies, a copy of the model</small>"]
  take --> dialog["ProcessExportDialog<br/><small>rows with bodies and files</small>"]
  dialog -->|"hc_plan_process_export, beside the window"| plan["plan_by_process()<br/><small>one maker for each process</small>"]
  dialog -->|"hc_write_process_export, beside the window"| write["every file in memory first,<br/>then group by group"]
  plan --> dialog
  write --> folders["project/cut, project/laser, project/print, project/cnc"]
```

A **maker** turns a group into files. `built_in_makers()` has four:

| Group | Files | How |
|---|---|---|
| `cut` | `cut-list.csv` and `plans.pdf` | the [cut list](cut-list.md), and the [plans](plans.md) with the paper, the sheets and the order that the project keeps. The core gives the pages and the window draws the PDF from them (`hc_process_export_plans`, `hc_give_process_export_plans`), because the core does not write PDFs |
| `laser` | one DXF for each stock | the outline of the largest flat face, as often as the part is placed and at least once, side by side at true size, 5 mm apart, no allowance for the beam. The file is named after the stock; without one, after the measured thickness ("6 mm sheet.dxf") |
| `print` | one 3MF | on the plates of the Print tab when they hold every printed body in one file, else side by side |
| `cnc` | a STEP file for each part, however often it is placed | exact faces, as [Export](export.md) writes them |

The groups `cast` and `electronics` are shown with the files they will have and "nothing to write yet".

- The number of parts counts the placings in Assembly ([one count for every list](bill-of-materials.md#one-count-for-every-list)). "Not placed in Assembly: Knob" names the drawn
  parts that are not placed while others are: they are not in the cut list and the plans, and once in the laser file.
- A group that cannot be written (an outline that is open, a body with a hole) keeps its reason in its row; the others are written.
- All files are made in memory before the first is written. Until then **Cancel** leaves the disk as it was. The files of one group
  are written all or none.
- A folder with the project's name is not overwritten without a question, and then only files of the same names are replaced. Files of an
  earlier export that are no longer made stay there.

**To add a group's files:** write a `Maker` and add it to `built_in_makers()`; the dialog then offers it. It is given the bodies that
passed the rule above.

## In the code

| File | What it does |
|---|---|
| `src/core/print/process.h`, `.cpp` | The process of a body, the rule for the outputs, the command `set_process`, the view `print_processes` |
| `src/core/exchange/by_process.h`, `.cpp` | The groups, the makers, planning and writing |
| `src/core/hc_process_export.cpp` | `hc_take_process_export`, `hc_plan_process_export`, `hc_write_process_export`, `hc_free_process_export` |
| `src/shell/process_chips.h`, `.cpp` | The chip: picture, word and colour of each process |
| `src/shell/body_processes.h`, `.cpp` | `BodyProcesses`: the menu and what it changes; `ProcessFilter`: the list over the tree |
| `src/shell/model_tree.cpp`, `properties_name.cpp` | Where the chips stand |
| `src/shell/process_export.h`, `.cpp` | The C functions, called beside the window |
| `src/shell/process_export_dialog.h`, `.cpp` | The dialog; `export_mode.cpp` opens it |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/library/process_test.cpp` | Where a process comes from, one step of Undo, saving, a change of type, pieces and copies (R-FAB-001); which bodies are in which output, and that a ref body still collides (R-FAB-002) |
| `tests/core/library/process_export_test.cpp` | The mill stand's folders, a group that fails beside others that are written, a group without a maker, reasons (R-FAB-003) |
| `tests/core/print_process_test.cpp` | The Print tab, refused commands |
| `tests/shell/process_chips_test.cpp` | Chips, menu by mouse and keyboard, several bodies in one step, the filter, the properties, a project with many bodies |
| `tests/shell/process_export_dialog_test.cpp` | The dialog with the mill stand, the question before replacing, Cancel, nothing to make, one reference picked by hand |
| `tests/shell/screens/wood_process.cpp` | The states of SCR-WOOD-09 for the pictures and the comparison with the design |

## Known limits

- **The pattern of a casting** is not written yet: its group is only listed.
- **The laser takes the largest flat face.** A body that is not a flat sheet is refused only when it has no flat face.
- **The files have not been used on a machine**, and the STEP and 3MF files not opened in another program as part of the tests.
- **Clauses of the export by process without an automated test** are queued as #375.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-26 | The page: the process of a body, which outputs it is in, export by process (#74) |
| 2 | 2026-12-27 | Queued tests named (audit, #371) |
| 3 | 2026-12-27 | The cut list is written as `cut-list.csv`; the test fit counts reference bodies (#81) |
| 4 | 2026-12-28 | The plans are written as `plans.pdf` into the folder of the cut parts (#82) |
| 5 | 2026-12-30 | The bill of materials (#104) |
| 6 | 2026-12-30 | Export by process counts the placings (#418) |
| 7 | 2026-12-30 | The [wiring list](wiring.md) is written as `wiring-list.csv` when the project has loose wires (#120) |
