---
title: Machined faces and geometric tolerances
---

# Machined faces and geometric tolerances

How a face is marked as machined with its surface finish, and how a drawing says that a face must be flat, square or in its place, as the
code on `main` is built (#87). It implements R-MACH-006 on the screen SCR-MACH-04, and R-DRW-010 and R-DRW-011 on [a drawing
sheet](drawings.md) (SCR-DRAW-01.E4, E7, E8, S3, S6). How far a single size may be off is on the page [Tolerances and fits](tolerances.md).

## What a member can do

- **Mark as machined** in the Machining toolbar: click the faces that a machine will cut to size, choose a finish from "Ra 0.8 · smooth as
  ground" to "Ra 6.3 · visible tool marks" or type another value, and press OK. The faces get a pale green tint and their finish as a symbol.
  A click on a marked face takes the mark away; a click on a row of the list changes its finish. **Show machined faces** in the view menu hides the tint.
  The tool works in Model and goes there when it is started in another workspace, such as [CAM](machining-jobs.md), where a click sets the zero of a job.
  A circuit board and the parts on it can be marked too.
- **On a sheet, each marked face has its finish symbol**, in a view that shows the face from the side. It follows the mark. The tool
  **Finish symbol** marks more faces by a click on their line or circle, and says how many marked faces no view shows from the side.
- **Tolerance** on a sheet says what must be right about a face. Click the face, choose one of six with a picture, read the
  sentence that says what it asks for, type a value and press OK:

| Name | What it asks for | Goes on | Datums |
|---|---|---|---|
| Flatness | The whole face lies between two flat planes this far apart | a flat face | none |
| Circularity | Every slice across the round face lies between two circles this far apart | a round face: cylinder, cone or ball | none |
| Perpendicularity | The face or the axis is square to the datum, within this distance | a flat face, a hole or a pin that is square to the first datum | 1 to 3 |
| Parallelism | The face or the axis keeps the same distance to the datum, within this value | a flat face, a hole or a pin that is parallel to the first datum | 1 to 3 |
| Position | The axis lies in a round zone of this diameter around its exact place | a hole or a pin | 1 to 3 |
| Runout | A gauge held against the face moves no more than this while the part turns about the datum | a round face, or a flat one at its end | 1 to 3, the first one round |

- **A datum is a face that others are measured from.** For a tolerance that needs one, click the face: it gets the next free
  letter by itself (A, B, C and on, without I, O and Q). **Use as datum** in the panel does the same. A round face stands for its axis.
- What does not suit the picked face is said with the reason, such as "Flatness is for flat faces · Try Circularity for a round one".
- A frame can be dragged, changed and removed. When its face or its datum disappears it turns amber, stays out of the PDF, and the hint bar offers
  **Pick a face for datum A** or **Pick another face**. The PDF options say "1 tolerance needs a look".

## How the parts fit together

```mermaid
flowchart TD
  tool["MachinedMode, MachinedPanel<br/><small>the tool in Model</small>"] -->|"mark_machined"| marks["faceMarks of the document<br/><small>face by its name, finish, datum letter</small>"]
  sheet["FaceTool, SymbolProperties<br/><small>the tools on a sheet</small>"] -->|"mark_machined, set_datum"| marks
  sheet -->|"add_geometric_tolerance"| frames["frames of the sheet"]
  marks -->|"marks_now()"| found["where each face is now"]
  found --> tint["tint and symbol in the 3D view"]
  found --> symbols["face_symbols<br/><small>places symbols beside the views</small>"]
  frames --> symbols
  symbols --> drawn["sheet_symbols<br/><small>screen and PDF</small>"]
```

| File | What it does |
|---|---|
| `src/core/marks/face_marks.h` | A mark: the [name of the face](naming.md), its finish, its datum letter. `marks_now()` says where each face is now, with all its pieces |
| `src/core/marks/commands.h` | `mark_machined`, `unmark_machined`, `set_datum`, `remove_datum`, and the view `machined_faces` |
| `src/core/drawing/geometric_tolerance.h` | The six characteristics, what each goes on, why a frame is refused, and its state |
| `src/core/drawing/geometric_tolerance_commands.cpp`, `geometric_tolerance_views.cpp` | The four commands for frames, and the view `geometric_tolerance` that the panel reads, with a picture for each characteristic |
| `src/core/drawing/face_lines.h` | Which faces a view shows from the side, as a line or a circle |
| `src/core/drawing/face_symbols.h` | Lines and texts of the symbols, and free places for them, together with the [dimensions](drawings.md#dimensions) |
| `src/shell/finish_choice.h`, `machined_mode.h`, `machined_panel.h` | The choice of a finish, and the tool in the Model workspace |
| `src/shell/face_tool.h`, `geometric_panel.h`, `symbol_properties.h`, `sheet_symbols.h` | The two tools on a sheet, the panel (E8), the properties (E7), and the drawing of the symbols |

### What is kept

`faceMarks` of the document holds one mark for each face, with `finish`, `datum` or both. The marks belong to the part and
not to a sheet, so every sheet shows the same letters. A mark keeps to its face through changes, saving and undo. When a face is divided, all pieces
have the mark. When a face is only guessed or is gone, the mark stays in the list and says so; it is shown nowhere else until the face is marked again.
Marks of a part that is deleted go with it. Fields that this version does not know are kept.

A sheet keeps its frames as `geometricTolerances`: the face, the characteristic, the value in millimetres, the datum letters, and the place when it was dragged.
Its text and state are worked out each time the sheet is read. Finish symbols and datums are never kept on a sheet. A finish
symbol that needs a leader stands clear of all lines: on the line of another face it would seem to be about that one.

The window reads the marks after every change, but not while a rebuild runs or waits: reading them works the shapes out, and in
a drag they must wait until the pointer rests (R-HIST-016). A project without marks works out no shape for them.

`marks_now()` and the view `machined_faces` are what a later tool reads. An allowance for a casting (#89) needs the body, the
numbers of the faces and the finish, and gets them from there.

Sizes that are measured to a machined face get their place first in [Import model dims](drawings.md#import-model-dims).

## Which standard the symbols follow

Small text on the sheet names it: "Geometric tolerances and datums: ASME Y14.5-2018" and "Finish symbols: ISO 1302:2002, Ra in µm". The texts of the standards
have to be bought and **were not read**. What the symbols look like and mean was taken from these open pages, all read on 2026-12-28:

| Source | Use |
|---|---|
| [Geometric dimensioning and tolerancing, Wikipedia](https://en.wikipedia.org/wiki/Geometric_dimensioning_and_tolerancing) | The six symbols, which take a datum, and that position is for a feature of size |
| GD&T Basics: [flatness](https://www.gdandtbasics.com/flatness/), [circularity](https://www.gdandtbasics.com/circularity/), [perpendicularity](https://www.gdandtbasics.com/perpendicularity/), [parallelism](https://www.gdandtbasics.com/parallelism/), [position](https://www.gdandtbasics.com/true-position/), [runout](https://www.gdandtbasics.com/runout/), [datum](https://www.gdandtbasics.com/datum/), [frame](https://www.gdandtbasics.com/feature-control-frame/) | What each asks for, the order in the frame, the letter in a box on a black triangle, and that a bore as datum is its axis |
| ASME: [Y14.5](https://www.asme.org/codes-standards/find-codes-standards/y14-5-dimensioning-tolerancing), [Y14.36](https://www.asme.org/codes-standards/find-codes-standards/y14-36-surface-texture-symbols) | Name and edition: 2018, reaffirmed 2024 |
| [Surface finish](https://en.wikipedia.org/wiki/Surface_finish) and [Surface roughness](https://en.wikipedia.org/wiki/Surface_roughness), Wikipedia | Ra 0.8, 1.6, 3.2 and 6.3 µm are the grades N6 to N9; ISO 1302:2002 was withdrawn for ISO 21920-1:2021 |
| [Surface finish symbols, Wevolver](https://www.wevolver.com/article/surface-finish-symbols-how-to-read-a-drawing-callout) | The form of the finish symbol: a V with a bar across for a face that must be cut, the value below the line |

The symbols are drawn by HackCAD; their sizes are our own choice. The finish symbol keeps the form of ISO 1302:2002, although that edition is
withdrawn: ISO 21920-1 adds a bar above, and whether ASME Y14.36-2018 writes the value in the same place was not found in an open source.

## Known limits

- **In Wireframe the green does not show**, as no face is drawn; what is written on the face does. In X-ray both show ([displays](viewport.md#the-four-displays)).
- **A cone, a ball or a slanted face gets no symbol on a sheet**, as no view shows it as a line or a circle.
- **Finish symbols and datum letters cannot be dragged**; frames can.
- **Only these six characteristics**, without the letters M and L in a circle, projected zones and composite frames.
- **A formula typed as value is worked out once** and does not follow its parameters.
- **No value is suggested.** What a machine can hold depends on the machine; ask the shop.
- **HackCAD does not check a real part**, and the exact place that position is measured from must be given by dimensions of the sheet.
- **A finish is always Ra in µm**, also on an inch sheet, as the small text says.
- **No sheet was given to a machine shop yet.**

## Tests

| Test | What it checks |
|---|---|
| `FaceMarks.*` in `tests/core/face_marks_test.cpp` | R-MACH-006 TC-1 and TC-2: six faces in one step, changes, divided and lost faces, the file, what a casting asks |
| `FinishSymbols.*` in `tests/core/finish_symbols_test.cpp` | R-DRW-010 TC-1 to TC-3: the general tolerance, one symbol for each face, places that cover nothing, a face that no view shows |
| `GeometricTolerance.*` in `tests/core/geometric_tolerance_test.cpp` | R-DRW-011 TC-1, TC-3 and TC-4: what goes on what, letters, refusals, a lost datum and a lost face, formulas |
| `viewport_machined_test` | The tool in the window: clicks, list, tint and symbols, in each display |
| `sheet_symbols_test` | R-DRW-011 TC-2, and R-DRW-010 TC-3 in the window; repair, dragging, the PDF read back |
| `screens_test` | SCR-MACH-04, and the panel E8 and state S6 of SCR-DRAW-01 |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: Mark as machined, finish symbols, datums and geometric tolerances (#87) |
| 2 | 2026-12-29 | What shows in the displays of the view (#107) |
