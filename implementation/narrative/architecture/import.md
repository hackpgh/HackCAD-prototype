---
title: Import and references
---

# Import and references

How a file from another program becomes a body, as the code on `main` is built (#53): STEP with exact faces, as a part to work on or as a
reference; STL, OBJ and 3MF as a mesh to model around. It implements R-XCH-006 and most of R-XCH-008, with the dialogs DLG-EXPORT-04
(Import) and DLG-EXPORT-05 (Move a reference), the use case UC-EXPORT-05 and the flow FL-EXPORT-03. The work in the core is that of
A-XCH-1 (P2, P5, K6). Writing STEP is on [Export](export.md#step).

## From a file to a body

```mermaid
flowchart TD
  menu["File > Import…, the search,<br/>files dropped on the view"] --> dialog["ImportDialog<br/><small>DLG-EXPORT-04</small>"]
  dialog -->|"LatestJob: readImport(), on a worker"| child["HackCAD --read-import<br/><small>a process of its own: serveImport()</small>"]
  child -->|hc_read_import| read["exchange::read_import_file()"]
  read -->|STEP| step["kernel::read_step()"]
  read -->|"STL, OBJ, 3MF"| mesh["read_stl(), read_obj(), read_3mf()"]
  child -->|"import_file, a JSON object in a temporary file"| dialog
  dialog -->|"hc_report_import, hc_import_mesh"| shown["kind, size, faces not read, preview"]
  dialog -->|"Import: hc_import_command, then hc_execute"| command["command import<br/><small>one step of undo</small>"]
  command --> model["Model.geometry: shapes by their SHA-256<br/>and one step Import for each body"]
  model --> worker["eval::model_imports::import()"]
```

Reading changes nothing in the project. Part or reference, and the unit of a mesh, are chosen after it, so neither reads the file again.

### Why another process reads the file

The STEP reader of Open CASCADE trusts its input. On damaged files it follows circles and deep chains until the stack ends, and uses entities
that failed its own check. So:

- **`step_read.cpp` looks first.** It reads the text into a table of entities, refuses circles, references deeper than 200, brackets deeper than 100,
  assemblies deeper than 100 and more than 10,000 bodies, all with a reason, and sets entities aside that the kernel's own check refuses.
  A unit that only lacks its dimensions stays: makers of connectors write the degree with `NAMED_UNIT(*)`, and the kernel does not need them.
- **What still goes wrong ends another process.** The app starts itself with `--read-import`; `main()` calls `serveImport()` before anything
  else. A crash there is the message "Can't read ‹file›: its text is damaged", and nothing is lost. **Cancel** ends that process, so it
  takes effect at once, also inside the kernel.
- A part that a STEP file names in **another file** is never opened; the message names it and says to export it as one file, or to import the parts.

The path goes to the process by its standard input, the answer comes in a temporary folder that is deleted, and progress on the standard output.
The process works in that temporary folder and opens no window.

### What is read

| File | Becomes | Unit |
|---|---|---|
| STEP (AP203, AP214, AP242) | Each product one part, once; each place of an assembly one body, with the name and colour of the file | The file's, turned into mm |
| STL, binary or as text | One mesh. The content decides which of the two it is, because some binary files begin with `solid` | Asked for |
| OBJ | One mesh of all faces; a face with more corners becomes triangles | Asked for |
| 3MF | One mesh of all that the file builds | The file's |

Gaps up to 0.01 mm between faces are closed. Faces that cannot be read are counted, the dialog says "2 of 140 faces couldn't be read", and
**Import anyway** brings in the rest. What does not enclose a volume comes in as a surface, and its part has the state "check".
A STEP file whose text is not UTF-8 is read as Latin-1, so that the ä in a name from an older program stays one.

A file may have 1 GiB, a mesh 2,000,000 triangles, and a 3MF file 600 MiB when unpacked; more is refused with both numbers. A mesh whose
longest side is under 1 mm or over 10 m makes the dialog ask whether the units are right.

## In the project

The command `import` puts the shapes into `Model.geometry`: text by its SHA-256, so a screw that is there a hundred times is kept once. For each body
there is one step of type `import` with the hash, the place (nine numbers of a rotation, three of a shift), the scale of a mesh, the
name, the colour and the name of the file. The project does not need the file afterwards.

`eval::model_imports::import()` takes the shape back. It computes the SHA-256 first, which finds damage by accident. Because somebody who alters a
project can also write a fitting hash, the text is then read by a [checked reader](kernel.md#shapes-kept-as-text) and never by the kernel's own. A text that
is refused makes the step say so; the rest of the project opens. The same reader is used during the import, so a file whose shape could not be read
back later is refused at once, with the reason. The faces are named `import` with a number, in the order of the file.

The view `imports` lists the bodies that came from files, with file, colour, place, and whether they are references or meshes.

## References

A reference is grey and see-through, has a padlock in the model tree, and is left out of every export. It can be measured, moved, hidden and
deleted.

- **It is not changed.** `refuse_changed_reference()` compares the model before and after every command, so no tool needs a rule of its own: a step that
  would cut, round, copy or join a reference is refused with "References can't be changed". A sketch on a flat face of a STEP reference, and an extrude
  up to one, are allowed.
- **A mesh has no exact faces.** Tools that want a face say so. Its corners attract the pointer while a sketch is drawn: a place within 6 px of a corner, seen on the
  plane of the sketch, is that corner exactly; Alt switches this off for as long as it is held.
- **Move…** (DLG-EXPORT-05) asks where the zero point of the reference lies, as three lengths; formulas work. It is one step of undo. It does not turn.
- **Hide** is a matter of the view. It is not saved and is no step.

## In the code

| File | What it does |
|---|---|
| `src/core/kernel/step.h`, `step_common.h`, `step_read.cpp` | `read_step()`: the checks, the reader, products, places, names, colours, closing gaps; `kept_shape()` |
| `src/core/exchange/mesh_file.h`, `.cpp`, `three_mf.cpp` | The meshes, by code of our own; the archive of a 3MF is read with [`zip.h`](files.md) |
| `src/core/exchange/import_file.h`, `.cpp` | One file to one JSON object, `import_file` in the schema; the report, the preview and the command made from it |
| `src/core/exchange/import_commands.h`, `.cpp` | The commands `import` and `move_reference`, the view `imports` |
| `src/core/exchange/references.h`, `.cpp` | The rule that a reference stays |
| `src/core/eval/model_imports.h`, `kept_mesh.h` | The step of an imported body; a mesh as text and as it is drawn, with its sharp edges |
| `src/core/hc_import.cpp` | `hc_read_import`, `hc_pack_import`, `hc_open_import`, `hc_report_import`, `hc_import_mesh`, `hc_import_command`, `hc_free_import` |
| `src/shell/import_reader.h`, `.cpp` | Both ends of the other process |
| `src/shell/import_dialog.h`, `.cpp` | `ImportDialog`, DLG-EXPORT-04 |
| `src/shell/move_reference_dialog.h`, `.cpp` | `MoveReferenceDialog`, DLG-EXPORT-05 |
| `src/shell/imported_bodies.h`, `.cpp` | The colours in the view, what is hidden, the meshes that attract the pointer |
| `src/shell/import_mode.h`, `.cpp` | `ImportMode`: menu, search, dropping files, the menu of a reference in the tree |

**To add a kind of mesh file:** a pure function from bytes to `MeshFile` beside `read_stl()`, its ending in `import_file.cpp` and in the list of
`ImportMode`, and rows in the tests of damaged files. It must take any bytes.

## Tests

| Test | What it holds |
|---|---|
| `tests/core/step_file_test.cpp` | Units, products, places, names and colours; missing faces and gaps; circles, deep chains, assemblies in themselves or doubling themselves, parts in other files; bytes changed at random; `kept_shape()` |
| `tests/core/mesh_file_test.cpp` | STL of both kinds, OBJ, 3MF with units, uses and places; every file cut off at each place or changed at random; too many triangles; an archive that unpacks to too much |
| `tests/core/import_test.cpp` | The command, undo, saving and opening, equal shapes kept once, geometry whose hash does not fit, references that stay, moving, meshes that are measured but not cut |
| `tests/core/kept_shape_test.cpp` | Shapes come back as they were; damaged ones, with a fitting hash too, make the step fail and never end the program ([Kernel adapter](kernel.md#shapes-kept-as-text)) |
| `tests/shell/import_dialog_test.cpp` | The dialog with the real second process: kinds, sizes, units, damaged and wrongly named files, missing faces, a reader that crashes, Cancel in a large file, dropping several files, moving and hiding |
| `tests/shell/viewport_import_test.cpp` | Colours and see-through references in the picture, and the corners of a mesh that attract the pointer |
| `tests/shell/screens/dlg_import.cpp` | The states of both dialogs for the pictures, the focus order, the idle test and the comparison with the mockups |

## Known limits

- **SVG and DXF** are not read yet, and neither is a colour of a single face in a STEP file.
- **Views, drawings, tolerances and the history** in a STEP file are not taken: it gives shapes, places, names and colours.
- **A mesh stays a reference.** There is no way yet to make a solid of it.
- **A reference is moved, not turned.**
- **A library part inserted as a reference** waits for the library.
- **The whole mesh is one face**: Measure gives its size and the distance of points, not the size of a flat part of it.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-21 | The page: import of STEP, STL, OBJ and 3MF, and references (#53) |
| 2 | 2026-12-21 | Kept geometry is read by a checked reader, not trusted because of its hash (#306) |
| 3 | 2026-12-26 | References are left out of 3MF files and the parts list by the rule for the process of a body (#74) |
| 4 | 2027-01-01 | Units without dimensions are read (#117) |
