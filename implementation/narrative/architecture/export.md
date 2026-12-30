---
title: Export
---

# Export

How bodies become files for a slicer or another program, as the code on `main` is built (#51, #53, #52): STL, binary, in three qualities, with a
preview of the triangles and a check that every body is a closed solid; STEP with exact faces; and 3MF with plates and colours for a
slicer, which it can open. It implements R-XCH-001 (STL), R-XCH-002
(closed solids only), R-XCH-007 (STEP), R-XCH-004 and R-XCH-005 (3MF and the slicer) and most of R-XCH-003 (the export sheet), on the dialog DLG-EXPORT-01 with the use cases UC-EXPORT-01 and UC-EXPORT-03 and the flow FL-EXPORT-01. The work in the core
is that of A-XCH-1; the functions are A-API-1 P6.

## From a body to a file

```mermaid
flowchart TD
  bodies["the bodies of the last rebuild"] -->|"hc_take_export: a copy, on the window's thread"| taken["hc_export"]
  taken -->|"hc_make_export, on a worker"| mesh["kernel::accurate_mesh()<br/><small>measured, and finer where it is over</small>"]
  mesh --> check["exchange::check_facets()<br/><small>weld, take out slivers, look at every edge</small>"]
  check -->|"open edges, triangles"| dialog["ExportDialog<br/><small>DLG-EXPORT-01</small>"]
  check -->|hc_export_mesh| preview["ExportPreview<br/><small>E6</small>"]
  dialog -->|"hc_plan_export: names, sizes, what is there"| dialog
  dialog -->|"Export: hc_write_export, on a worker"| stl["exchange::write_stl()"]
  dialog -->|"Export as 3MF"| plan["exchange::plan_3mf()<br/><small>slots and plates of the Print tab</small>"]
  plan --> tmf["exchange::write_3mf()<br/><small>a zip of XML, in the slicer's form</small>"]
  tmf --> files
  files -->|"Save and open"| slicer["slicers::open()<br/><small>does not wait</small>"]
  dialog -->|"Export as STEP"| step["kernel::write_step()<br/><small>exact faces, each part once</small>"]
  step --> files["exchange::write_files()<br/><small>all files or none</small>"]
  dialog -->|"Show me"| edges["ExportMode<br/><small>red edges in the view</small>"]
  dialog -->|"Split for printing"| split["the Split tool"]
```

`hc_take_export()` takes the shapes as the last rebuild left them, and refuses with `HC_BUSY` while one runs. Everything after it works
on that copy: it needs no context, runs on any thread, and changes neither the document nor the shapes. The view `export` gives the
bodies that can be exported and the numbers of the three qualities.

### How exact a mesh is

| Quality | Largest distance | Largest angle between neighbours |
|---|---|---|
| Draft | 0.25 mm | 30° |
| Normal | 0.1 mm | 15° |
| Fine | 0.02 mm | 5° |

The mesher of Open CASCADE goes over the tolerance it is given on leaning and cut round faces: by up to half as much in distance, and some
triangles whose corners all lie on the edge of a cut stand askew by many times the angle. `accurate_mesh()` therefore looks at every
curved face of the result. A triangle that stands askew gets the other diagonal with its neighbour where that is better for the worse of
the two; then the distance at the middles and sides, and the angle between neighbours, are measured, and a mesh that is over is made
again more finely, at most six times. Distance comes before angle: where a face runs to a point, slivers keep a larger angle, because a
finer mesh would only make more of them. It uses the kernel's second algorithm (Delabella): on a face with 113,692 triangles it takes
0.42 s, and the usual one, whose time grows with the square of the points, 4.2 s (Apple silicon).

`tessellate()` for the screen is unchanged; both share `meshed_copy()` and `mesh_from()`.

### Closed or not

`check_facets()` rounds the corners to the numbers a file holds, joins those closer than 0.001 mm, takes out triangles without an area,
and then wants of each edge exactly two triangles that run along it in opposite directions. Every edge without that is an open edge, with
its two ends in mm. A body with one is not written, nor is one whose step failed (its last good shape on the screen is not what the
project says); the other bodies are.

### STEP

STEP takes the shapes themselves and no triangles, so the quality does not apply and is not shown; the preview shows the triangles
that an STL file would have. A body whose triangles do not close can still go into a STEP file.

- **Two kinds:** AP242, which is suggested, and AP214 for older programs. The file is in millimetres, whatever units the project shows.
- **A part once.** Bodies that came unchanged from the same shape of an imported file are one product with several places, as they were in that
  file; every other body is a product of its own. Names and colours go with them. `eval::model_imports::unchanged()` says which
  bodies are untouched.
- **One file with all bodies** is suggested, because a STEP file keeps them apart; one file for each can be chosen. The app remembers this for each format.
- **Threads that are only shown** (R-HOLE-006) are plain cylinders in the file. The dialog counts them and says so.
- **The same project gives the same bytes:** the clock, and a number that the kernel counts up as long as it runs, are taken out.

The writer of Open CASCADE loses the colour of a part whose shape carries a place of its own, without a message. `step_write.cpp` therefore gives
it every shape without a place and puts the place on the use of the part.

### 3MF for a slicer

A 3MF file is a zip archive of XML. HackCAD writes it with its own `core/zip.h` (stored, not compressed), so no library is added;
`xml_tags.h` escapes the text. `write_3mf()` is a pure function from triangles, slots and places to bytes, and `plan_3mf()` decides
which files there are and what is in each:

- **Each body is one object** with its name, in millimetres; a copy on a plate is an item with its place.
- **The slot of a body** is the object's extruder; **a face with a slot of its own** paints its triangles. The two slicers write that
  differently, so the file follows the slicer chosen under **Open with** (E8), else the slicer of the chosen printer, else Bambu Studio:

  | Slicer | Paint | Plates | Settings beside the model |
  |---|---|---|---|
  | Bambu Studio | `paint_color` on a triangle | one file with every plate | `Metadata/model_settings.config` |
  | PrusaSlicer | `slic3rpe:mmu_segmentation` on a triangle | one file per plate, `‹project›-plate-‹n›.3mf` | `Metadata/Slic3r_PE_model.config` |

  A slot is written as the slicers do: `4` for 1, `8` for 2, `0C` for 3, `1C` for 4 and so on. They know 16 slots: a face of a higher
  slot is printed from its body's slot, with a note (R-XCH-004 C7).
- **Slot 1 is no slot.** A body whose slot was never chosen, while others have one, is printed from slot 1, and the dialog says so
  (UC-EXPORT-03 X2).
- **Plates** come from the Print tab's packing. When they are out of date, the bodies go side by side on one plate and the dialog
  says so (R-XCH-005 C7). A body that is on no plate is left out of the plates, with a note.
- The title is the project's name and the application HackCAD and its version; the same project gives the same bytes.

3MF is in millimetres, so the unit and the quality of a mesh still apply but the inches are disabled; E4 (one file per body) is
disabled with the reason in its tip, because the slicer decides that.

### All files or none

`write_files()` writes each file beside its place first. Only when all are complete do they take their places; when one cannot, those
that were replaced come back. After an error, a cancel or a full disk the folder is as it was. The bytes of a file are made when it is
its turn, so only one is in memory.

`file_names()` gives `‹project›-‹body›.stl`, or `.step`; 3MF files are `‹project›.3mf`, or `‹project›-plate-‹n›.3mf` for PrusaSlicer. References and bought parts are left out, unless one alone is picked by hand ([How each body is made](processes.md#which-bodies-count)). Characters that Windows, macOS or Linux do not allow become `-`, and equal names, also those
that differ only in capital letters, get `-2`, `-3`.

## The dialog

`ExportMode` puts "Export…" (Ctrl+E, Cmd+E on a Mac) into the File menu and the command search, and opens the dialog for the selected bodies, or for
every visible one. A selected sketch is no body, so the bodies offered with it are those of an empty selection. `ExportDialog` makes the triangles with a `LatestJob` beside the window and keeps the result of every quality seen
while it is open, so going back to one is immediate. It shows:

- the bodies, with **Change** to tick others; the format, the quality with its tolerance, one file per body or one file, and the unit;
- the preview from the front, right and above, each triangle flat with its sides as lines, with the number of triangles and the size of
  all files;
- the folder and the file names, which can be typed over. A typed name stays when other choices change;
- what only the member can settle, above the buttons: a body that is not closed (**Show me**), a body larger than the printer's bed
  (**Split for printing**, from the view `bed_check` of [Printers and the bed check](printers.md)), a folder that cannot be written to, and
  files that are there already (Replace, Keep both, Cancel).

**Open with** lists the slicers HackCAD writes for; **Save and open** writes the files and starts that slicer with them
(`slicers::open()`, through `open -a` on a Mac, so one that runs already takes them) without waiting for it. `slicers::find()` looks for
the program the member chose for that slicer, else where its installer puts it: `/Applications` and `~/Applications` on a Mac,
`Program Files` on Windows, the `PATH` and Flatpak on Linux. When it is not found or does not start, the files are saved and the dialog
says where, with **Choose the program…**; the program chosen there is remembered (`Settings::slicerProgram()`). On the Print tab,
**Export 3MF** opens the dialog with 3MF and the printed bodies.

**Show me** closes the dialog and draws the open edges in red over the model with a warning triangle; `ExportMode` is the view layer
`OpenEdges` for that. They go with Esc or when the bodies change.

Format, quality and folder of the last 30 exported projects are kept on this computer (`Settings::lastExport()`); the folder is suggested
only while it exists. Otherwise `ProjectFiles::folderOf()` gives the folder of the project's file, or that of the last project.

## In the code

| File | What it does |
|---|---|
| `src/core/kernel/meshing.h`, `tessellate.cpp`, `accurate_mesh.cpp` | The mesh of the kernel, shared by the screen and the export; `accurate_mesh()` measures and refines it |
| `src/core/exchange/shapes.h`, `.cpp` | The qualities, the bodies to export, `make_ready()` |
| `src/core/exchange/facets.h`, `.cpp` | `check_facets()`: welding, slivers, open edges; `to_draw()` for the preview |
| `src/core/exchange/stl.h`, `.cpp` | `write_stl()`: binary or ASCII, mm or inches; the same bytes on every computer |
| `src/core/kernel/step.h`, `step_common.h`, `step_write.cpp` | `write_step()`: products, places, names, colours; AP242 or AP214 |
| `src/core/exchange/step_export.h`, `.cpp` | Which bodies are the same part, and how many threads are plain |
| `src/core/exchange/names.h`, `.cpp` | `safe_name()`, `file_names()` |
| `src/core/exchange/three_mf_write.h`, `.cpp`, `xml_tags.h` | `write_3mf()`: objects, items, paint, plates and the slicer's settings, as a zip of XML |
| `src/core/exchange/three_mf_plan.h`, `.cpp` | `print_marks()`, `plan_3mf()`: which files, which bodies on which plate, the notes |
| `src/core/exchange/files.h`, `.cpp` | `write_files()`: all or none, on `disk::Disk` |
| `src/core/exchange/views.h`, `.cpp` | The view `export` |
| `src/core/hc_export.cpp` | `hc_take_export`, `hc_make_export`, `hc_export_mesh`, `hc_plan_export`, `hc_write_export`, `hc_free_export` |
| `src/shell/export_job.h`, `.cpp` | The C functions for the window, on any thread |
| `src/shell/export_dialog.h`, `.cpp` | `ExportDialog`, DLG-EXPORT-01. `ExportDialog::Work` holds what goes outside (making, writing, the folder dialog, the file manager), so that tests put in their own |
| `src/shell/export_choices.h`, `.cpp`, `form_rows.h`, `.cpp` | The choices of a format, what is remembered; the rows that the dialogs of files share |
| `src/shell/export_preview.h`, `.cpp` | `ExportPreview`: one picture for each change, on a renderer of its own |
| `src/shell/slicers.h`, `.cpp` | The slicers, where they are installed, starting one with the files |
| `src/shell/export_mode.h`, `.cpp` | `ExportMode`: menu, shortcut, search, the open edges, the way to the Split tool |

**To add a format:** a pure function from `Facets` (or from the shapes) to bytes beside `stl.h`, its name in `export_options` of
`hc_schema.json` and in `hc_export.cpp`, and the button in `ExportDialog::makeForm()`.

## Tests

| Test | What it holds |
|---|---|
| `tests/core/export_test.cpp` | A cube is 12 triangles and 684 bytes (R-XCH-001 TC-1); the distance and the angle of round bodies in each quality; places, units, merging; open and turned triangles found (R-XCH-002 TC-1); names; a failed or stopped export leaves the folder as it was; a large mesh in time |
| `tests/core/step_export_test.cpp` | A part that is there twice goes out in both kinds and comes back the same, by HackCAD's own reader (R-XCH-007 TC-1); references left out and plain threads counted (TC-2); files of their own, a stop, equal bytes |
| `tests/core/three_mf_test.cpp` | A file read back by its own reader: objects, slots, paint in both forms, plates (R-XCH-004 TC-1, TC-2); faces over slot 16 (TC-3); Prusa's file per plate, out-of-date plates side by side (R-XCH-005 TC-1); the same bytes |
| `tests/naming/export_test.cpp` | Every model of the naming corpus is a closed solid in all three qualities (R-XCH-002 TC-2), read back from the file by a checker that shares no code with the core (`tests/core/stl_reader.h`) |
| `tests/shell/export_dialog_test.cpp` | The files of the visible and of the selected bodies, names, one file, inches, the preview, a body larger than the bed, files that are there, cancel and failure, what is remembered, open edges in the view, nothing to export; a 3MF file opened by a stand-in slicer, a slicer that is not found and the program chosen instead (R-XCH-005 TC-2) |
| `tests/shell/screens/dlg_export.cpp` | The states of the dialog, for the pictures, the focus order, the idle test and the comparison with the mockup |

## Known limits

- **PDF** continues in the PDF options, described in [Drawing sheets](drawings.md#the-pdf); in the Drawing workspace Ctrl/Cmd+E opens them directly. DXF and SVG are disabled until a flat face, or one sketch and nothing else, is selected, and then continue in the cutting dialog of [Files for the laser cutter](cutting.md).
- **STEP files have not been opened in another program** as part of the tests (R-XCH-007 TC-M1 asks for that by hand). HackCAD reads its own files back.
- **3MF files have not been opened in a slicer** as part of the tests. They are read back by HackCAD's own reader and were checked with
  `unzip -t` and `xmllint`; loading them into Bambu Studio and PrusaSlicer is a check by hand (R-XCH-004 TC-M1).
- **Slots over 16** are not painted; the slicers have no code for them.
- **On Linux** an AppImage that is not on the `PATH` is not found: choose it once with **Choose the program…**.
- **ASCII STL** is an option of the core without a control in the dialog.
- **Export by process** is an entry of its own in the File menu ([How each body is made](processes.md#export-by-process)); the arrow beside Export is not built.
- **One sketch per file:** with two sketches selected, or a sketch and a body, DXF and SVG stay disabled.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-21 | The page: STL export, the check of the solids and the export sheet (#51) |
| 2 | 2026-12-21 | STEP with exact faces, in AP242 or AP214, and references left out (#53) |
| 3 | 2026-12-22 | DXF and SVG lead to the cutting dialog when a flat face is selected (#71) |
| 4 | 2026-12-23 | 3MF with plates and colours for Bambu Studio and PrusaSlicer, and Save and open (#52) |
| 5 | 2026-12-25 | PDF leads to the options for drawing sheets (#70) |
| 6 | 2026-12-26 | Bought parts are left out like references, and one picked by hand is written (#74) |
| 7 | 2026-12-27 | The sketch that the export dialog does not offer (audit, #371) |
| 8 | 2026-12-30 | DXF and SVG also for one selected sketch (#361) |
