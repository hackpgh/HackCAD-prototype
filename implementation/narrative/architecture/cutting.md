---
title: Files for the laser cutter
---

# Files for the laser cutter

How a flat face or a sketch becomes a DXF or SVG file for a laser cutter or a router, as the code on `main` is built (#71). It
implements R-XCH-010 (DXF), R-XCH-011 (SVG), R-XCH-012 (the outline check and the kerf) and R-XCH-013 (cutting profiles) for A-XCH-1
and A-PROF-1, on the dialog DLG-EXPORT-02 with the use case UC-EXPORT-02 and the flow FL-EXPORT-02. Both file formats are written by
HackCAD itself, as plain text, without a library.

## From a face or a sketch to a file

```mermaid
flowchart TD
  face["a flat face of a body"] -->|"kernel::face_edges()<br/><small>edges on the face's plane, seen from outside</small>"| pieces
  sketch["a sketch"] -->|"cutting::sketch_pieces()<br/><small>no points, construction lines or references</small>"| pieces["Pieces<br/><small>lines, arcs, circles, ellipses, cubic curves</small>"]
  pieces -->|"hc_take_cutting: a copy"| taken["hc_cutting"]
  taken -->|"arrange(): ends 0.001 mm apart joined"| flat["contours: Outline, Hole n, Line n, Engraving n<br/>gaps up to 1 mm"]
  flat -->|"hc_check_cutting(options)"| report["counts, gaps, overlaps,<br/>kerf troubles, the contours as cut"]
  report --> dialog["CuttingDialog<br/><small>DLG-EXPORT-02</small>"]
  dialog -->|"Join: hc_close_cutting_gaps"| flat
  dialog -->|"Export: hc_write_cutting"| laid["lay_out(): kerf, lower left at 0,0"]
  laid --> dxf["dxf_text()"]
  laid --> svg["svg_text()"]
  dxf --> file["disk: written whole or not at all"]
  svg --> file
```

`hc_take_cutting()` takes `{"sketch": id}` or `{"body": id, "face": n}` from the last rebuild and refuses with a reason the dialog shows:
"Pick a flat face or a sketch." for a curved face, "There is no sketch …", or the step that failed. Everything after it works on the
copy, so neither Join nor the kerf changes the model (R-XCH-012 C8): the next export starts from the same gaps.

### Contours

`arrange()` joins pieces whose ends are at most 0.001 mm apart (C1), then sorts closed contours into outlines and holes by how they lie in
each other; outlines run counter-clockwise, holes clockwise. On a face, an inner loop whose walls end at a floor that looks the same way
as the face is a recess, such as engraved text, and becomes an Engraving. Open ends at most 1 mm apart are a gap, each paired with its
nearest; ends further apart are a line drawn so on purpose. Each contour gets a key from its sources, so that the operation chosen for it
is found again next time.

The proposal (R-XCH-013 C4): outlines and holes Cut, engravings Engrave, open lines Engrave unless they have a gap, then Cut. Left-out
contours are not counted, checked or written. Contours that lie on each other or cross are named under the list but do not stop the
export.

### Kerf

A closed contour set to Cut moves by half the kerf to the right of its way: an outline outward, a hole inward (C5). Lines and arcs stay
lines and arcs; the corners that open up are closed with arcs of the kerf, as the beam cuts them; other curves become straight pieces
within 0.01 mm. A contour that vanishes or crosses itself is named with its narrowest width, such as "Hole 1: the 0.15 mm slot is narrower
than the cut.", and nothing is written until it is changed or left out (C6). Score and engrave lines never move.

### DXF

`dxf_text()` writes ASCII DXF, AC1015 (2000) or AC1009 (R12), in mm with `$INSUNITS` 4 and the extents in the header. The 2000 form has
the tables, block records, dictionaries and handles that 2000 readers expect (no paper-space layouts). Each operation's layer has the
profile's name, the nearest AutoCAD colour number and, in 2000, the exact colour as a true colour (group 420) and the line weight.
Lines, arcs and circles are LINE, ARC and CIRCLE; ellipses and other curves are ELLIPSE and SPLINE in 2000, and a POLYLINE within
0.01 mm in R12 or with "Polylines". Numbers have at most six decimals and never depend on the computer's language.

### SVG

`svg_text()` writes SVG 1.1 with `width` and `height` in mm and a `viewBox` in which one unit is 1 mm, y turned so that the part is the
right way up. Each operation is a group with its layer name as ID (made safe for XML; two operations on one layer share it). Cut and
score lines have no fill and the profile's colour and width; a circle is a `circle`, other contours one `path` each with arcs as arcs.
Engraved recesses are filled (even-odd), an engraved open line is a hairline. There is no text and no margin.

### Profiles

A profile is a JSON file: an ID, a name, a format, a kerf and the name, colour and line width of the cut, score and engrave layers. "HackPGH
laser" (DXF; CUT red, SCORE blue, ENGRAVE black; 0.025 mm; no kerf) and "Plain" (all black) are built in from `data/cutting`. The
`.json` files in `cutting` of the space's shared folder add or replace them; they are read on a thread of their own for at most a
moment, and a faulty file is skipped and named in the profile's tip. The layer names and colours are assumed until they have been
tried on HackPGH's laser (R-XCH-013 TC-M1).

## The dialog

Three ways in (I1): DXF or SVG in the export dialog (DLG-EXPORT-01) while a flat face, or one sketch and nothing else, is selected; **Export for cutting…** in the menu of a
face in the view; and the same in the menu of a sketch in the model tree. Without one of them selected, DXF and SVG in DLG-EXPORT-01 are
disabled and their tip says how to get there.

`CuttingDialog` shows the preview (`CuttingPreview`: cut solid, score dashed, engrave dotted in their profile colours, the kerf path
dashed grey, gaps circled in red with their size; wheel zooms, a drag pans, a double-click fits; a click on a contour chooses its row),
the format, the DXF version with Polylines, the profile, the kerf, and the contours, each with a sample of its line and its operation.
Under the preview the check reads, for example, "6 closed · 0 open" in green with a check mark, or in red with **Join** when there are
gaps. Join closes gaps under 0.01 mm at once and asks "Close a 0.4 mm gap with a straight line?" about each larger one. Open lines are
written only once "1 open line will be exported as it is" is ticked. Export asks where to save, writes the file and closes the dialog;
**Open with…** is disabled until a program can be chosen.

The choices (profile, format, version, polylines, kerf, folder and every contour's operation, for each face or sketch) are kept on this
computer for each project (`Settings::lastCutting()`); a project without any gets the profile used last.

## In the code

| File | What it does |
|---|---|
| `src/core/cutting/pieces.h`, `.cpp` | Lines, arcs, circles, ellipses and cubic curves in mm; their points within a tolerance |
| `src/core/cutting/sources.h`, `.cpp` | The pieces of a sketch, or of a face (`face_pieces()`) through `kernel::face_edges()` |
| `src/core/kernel/cut_face.h`, `.cpp` | The edges of a flat face on its plane, seen from outside; recesses marked |
| `src/core/cutting/contours.h`, `.cpp` | `arrange()`, `close_gaps()`, `proposed()`, `overlaps()` |
| `src/core/cutting/kerf.h`, `.cpp` | `kerfed()`: the move by half the kerf, and what vanishes or crosses |
| `src/core/cutting/layout.h`, `.cpp` | `check()` and `lay_out()`: what the file will have, at 0,0; `decimal()` |
| `src/core/cutting/profile.h`, `.cpp` | Profiles from `data/cutting` and the space folder |
| `src/core/profile_layers.h` | What the laser profiles, the saws and the printers share: `add_profile_layer()` puts the files of one layer into the list (a faulty file and a second file with an ID are recorded, an entry of an earlier layer is replaced where it stands), `built_in_profiles()` loads the shipped files |
| `src/core/cutting/writers.h`, `dxf.cpp`, `svg.cpp` | `dxf_text()`, `svg_text()` |
| `src/core/hc_cutting.cpp` | `hc_load_cut_profiles`, `hc_cut_profiles_text`, `hc_free_cut_profiles`, `hc_take_cutting`, `hc_check_cutting`, `hc_close_cutting_gaps`, `hc_write_cutting`, `hc_free_cutting` |
| `src/shell/cutting_job.h`, `.cpp` | The C functions for the window |
| `src/shell/cutting_dialog.h`, `.cpp` | `CuttingDialog`, DLG-EXPORT-02; `CuttingDialog::Work` holds the file and question dialogs so that tests put in their own |
| `src/shell/cutting_preview.h`, `.cpp` | `CuttingPreview`, E4 |
| `src/shell/export_mode.cpp`, `export_choices.cpp`, `face_menu.cpp`, `model_tree.cpp` | The ways in |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/cutting_test.cpp` | Outlines and holes; gaps found and closed on a copy (R-XCH-012 TC-1); kerf (TC-2); a slot narrower than the cut and a duplicate (TC-3); a sketch's curves without helping lines (R-XCH-010 TC-2, C7); the plate in both DXF versions (R-XCH-010 TC-1); the plate as SVG and its groups (R-XCH-011 TC-1, TC-2); profiles and the panel (R-XCH-013 TC-1) |
| `tests/core/cutting_files_test.cpp` | The plate as the kernel makes it, in both versions; a face seen from outside, flat at 0,0, also on a slanted side (R-XCH-010 TC-3); engraved recesses; the file waits for open lines and the sketch does not change; a refused slot; requests that cannot be met; a space's profiles |
| `tests/core/profile_files_test.cpp` | Faulty, doubled and replacing files of the laser profiles, the saws and the printers: the whole list with its order and owners, and every reason |
| `tests/core/cutting_readers.h` | A DXF reader and an XML reader that share no code with the writers: every file of the tests is read back with them |
| `tests/shell/cutting_dialog_test.cpp` | R-XCH-012 TC-1 in the dialog (Join, the question, the tick, a file read back, the sketch unchanged); R-XCH-013 TC-2 (a label set to Score stays so after a restart); a curved face and a missing sketch; the three ways in; a selected sketch leads to the same options as its menu, also in a project without a body (R-XCH-003 TC-2) |
| `tests/shell/cutting_job_test.cpp` | `cutting_job.cpp` without the dialog: built-in and space profiles and the refused one, the options as JSON, the report, closing a gap, the file waiting for open lines to be confirmed, the operation chosen for a contour in the file |
| `tests/shell/screens/dlg_export_cut.cpp` | The mockup state, open loop, export with open loops, kerf too wide and not flat, for the pictures, the idle test and the comparison with the mockup |

Outside the tests, an SVG written by them passes `xmllint --noout`, and the DXF of R-XCH-012 TC-1 opens in Inkscape's DXF reader with
its 17 lines on CUT at true size.

## Known limits

- **Drawing sheets** cannot be exported for cutting yet (R-XCH-010 C1); they come with the export of sheets.
- **Not tried on the laser.** The files have not been opened in HackPGH's laser software or cut (R-XCH-013 TC-M1); layer names and
  colours are those the specification assumes.
- **Open with…** is disabled: no laser program is found or started.
- **The [text of a sketch](decoration.md) is not written:** it is kept as a construction line, which the export of a sketch leaves out. Engraved text on a face is written as its outlines.
- **One face or sketch per file**; several parts on one sheet, nesting and the order of cuts are not done.
- **Faces with steps that fail** cannot be exported until the step is repaired.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-22 | The page: DXF and SVG for cutting, the outline check, kerf and profiles (#71) |
| 2 | 2026-12-27 | The queued refactor of the profile loaders (audit, #371) |
| 3 | 2026-12-27 | One loader for the profile files of the laser, the saws and the printers (#373) |
| 4 | 2026-12-30 | Text in a sketch exists and is not written to laser files (audit, #402) |
| 5 | 2026-12-30 | A selected sketch leads here from the export dialog (#361) |
