---
title: Bill of materials
---

# Bill of materials

How the program counts what has to be made and bought, and how it prints the list, as the code on `main` is built (#104). It implements R-ASM-010 on the screen SCR-ASM-03,
opened with **Print BOM** in the toolbar of [Assembly](assembly.md). The list is the view `parts_list` of the core. It is worked out new each time and never kept.

## What a member can do

- See the parts under Print, Cut, Laser, CNC, Cast and Buy, with how many, the size or cut length, the material and, where the library has one, the supplier part.
- Read the cut list beside what is cut, and the length to buy of open belts, with 5 % to clamp the ends, rounded up to the next 50 mm. The belts of [belt drives](belts.md) are under **Cables and belts**.
- Read the wires to buy under **Cables and belts**, one line for each colour: how many, and the length with 10 % spare. They come from the [wiring list](wiring.md).
- Print the list, or save it as a PDF, on Letter or A4. Up to 35 rows fit on one page. On further pages the heading of a group is repeated.
- Save it as a CSV file for a spreadsheet. Text that begins with `=`, `+`, `-` or `@` is written so that no spreadsheet runs it as a formula.
- Show only some processes in the tree of the Assembly tab, with the chips above it. "Showing 12 of 31" says how many parts are left; the view and what is chosen stay as they are.

## What is counted

| | Counted |
|---|---|
| Nothing is placed in Assembly | Every part of the project once |
| Something is placed | Each placing, through all sub-assemblies: a gantry with 4 screws that is placed twice needs 8 |
| Copies by a pattern or a mirror inside a part | Each copy, times the placings; also a mirrored copy that is no longer linked |
| Variants | The variant in use |
| Hidden placings | Yes: hiding only changes the view |
| References, and placings used as a reference | No |
| Wires | Each wire of the wiring list once, however often its parts are placed |
| A drawn part that is not placed while others are | No, and the list names it: "Not counted, as it is not placed in the assembly: Knob" |
| A part that has no shape now | No, and the list names it |

Library parts are one line when part, size, process and the settings that shape them are the same ([Inserting library parts](inserting-parts.md)). Drawn bodies are one line when name,
size and material are the same.

## One count for every list

The same count is used wherever the program gives a quantity, so a leg that is placed four times is four legs in all of them:

| Where | What follows the placings |
|---|---|
| [Cut list, lumber order, sheet layout](cut-list.md) | Every row, board and sheet. Drawn parts that are not placed are named |
| [Plan set](plans.md) | How many to make, on the page of each part; parts that are not placed have no page and are named |
| [Print tab](print-colours.md) | The number of copies, until the member chooses one; at least one |
| [Export by process](processes.md) | The number of parts, the cut list and the plans, and the outlines in the laser file |

These go by something else: an export of one body or of a selection as STL, STEP, 3MF or DXF has what was selected, once; the STEP files for the CNC are one for each shape; the
views of joints and cabinets count what is drawn; the [variant table](variants.md) has a quantity of its own for each variant.

## Files

| File | What it does |
|---|---|
| `src/core/library/parts_list.h` | The lines, the cut lengths, what is not counted; the views `parts_list` and `parts_list_csv` |
| `src/core/csv.h` | Fields and lines of a CSV file |
| `src/core/assembly/instances.h` | The placings through all sub-assemblies |
| `src/core/assembly/placings.h` | How often a part is made, and which drawn parts were forgotten: the one count for every list |
| `src/shell/bill_dialog.h` | The dialog: a table for each process, that a screen reader can read by column |
| `src/shell/bill_pages.h` | The same tables as pages |
| `src/shell/process_picks.h` | The chips above the tree of the assembly |

Both views are read beside the window, as they measure the bodies. While a new list is made the old one stays, and Print, PDF and CSV are off.

## Limits

- **How many of the project** are built is not asked: the list is for one.
- The numbers set for printing copies and those of other variants are not added.
- **Wires of a part that is placed more than once count for one.** The circuit has each part once, so a lamp that is placed twice has one set of wires. The window, the print and the
  PDF say so: "Placed more than once, with wires counted for one: Lamp". Buy the length for the others yourself. The CSV file does not have this line.
- Wires count also when their part is a reference or is not placed. A wire whose pin is not in the model has no length until one is typed; the list says how many there are.
- Wires on a [proto board](proto-boards.md) are not in the list.
- A [cable](safety-checks.md) and a cable chain have a line each. The wires in a cable are also in the lines by colour, so buy one or the other.
- There are no prices.

## Tests

| What | Where |
|---|---|
| R-ASM-010 C1 to C4, C7, C8: sub-assemblies, copies, variants, references | `tests/core/library/parts_list_test.cpp` |
| C10: the same numbers in the parts list, cut list, lumber order, sheet layout and plan set, over random placings | `tests/core/plans/placed_test.cpp` |
| C11: the wires by colour, in the view and in the CSV file, and a part with wires that is placed twice | `tests/core/circuit/wiring_list_test.cpp` |
| The dialog, one page for 35 rows, headings on further pages, the chips | `tests/shell/assembly_bill_test.cpp` |
| The screen against its design | `tests/shell/screens/asm_bill.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The page: the bill of materials and the filter by process (#104) |
| 2 | 2026-12-30 | One count for every list (#418) |
| 3 | 2026-12-30 | The wires by colour (#120) |
| 4 | 2026-12-30 | The belts of belt drives (#110) |
| 5 | 2026-12-31 | Cables and cable chains (#123) |
