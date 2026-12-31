---
title: Orient, supports and packing
---

# Orient, supports and packing

How the Print tab appears, how a body is laid on the bed, where it needs supports and how the bodies are packed on plates, as the
code on `main` is built (#50). It implements R-TYPE-010 (the tab comes with a printed body), R-PRT-006 (ways to lie), R-PRT-007
(supports), R-PRT-008 (packing) and R-PRT-009 (the tab's tools) on the screens SCR-PRINT-01 (E3, E4, E5, S1, S3, S4, I4, I5),
SCR-PRINT-02 and SCR-SHELL-02 (E1, the Print tab by rule). The searches are the work of A-PRT-1, what is kept of A-DOC-1, the
panels of A-UI-1.

## The parts

```mermaid
flowchart TD
  doc["print_setup in the document<br/><small>bodies: process, down, quantity<br/>packing: fingerprint, plates, leftOff</small>"]
  proc["set_process · view print_processes<br/><small>core/print/process.cpp</small>"] --> doc
  lying["printed bodies as triangles<br/><small>core/print/lying.cpp</small>"]
  doc --> lying
  lying --> orient["hull sides, candidates, overhangs<br/><small>core/print/hull.cpp, orient.cpp</small>"]
  lying --> pack["MaxRects packing<br/><small>core/print/pack.cpp</small>"]
  orient --> ov["views print_orient · print_supports<br/>command set_orientation<br/><small>core/print/orient_views.cpp</small>"]
  pack --> pv["view print_pack · print_plates<br/>commands set_plates · move_on_plate<br/><small>core/print/plates.cpp</small>"]
  ov --> shell["OrientPanel · PrintSupports<br/><small>shell, read apart (LatestJob)</small>"]
  pv --> strip["PrintPrep · PlateStrip"]
```

Nothing in `hull`, `orient` or `pack` knows the document: `lying.cpp` gives them the printed bodies as triangles (from
`kernel::Mesh`, joined at shared corners) and the printer, and writes their results as JSON. The slow views (`print_orient`,
`print_supports`, `print_pack`) are *apart* views: the shell reads them beside the window through a `LatestJob`, so a newer request
cancels the older one and the window keeps moving; each search checks its `stop` between bodies, hull steps and candidates.

## The tab and the process (R-TYPE-010)

`set_process {bodies, process}` gives bodies one of the processes of R-FAB-001 C1 (`print`, `cut`, `laser`, `cnc`, `cast`, `bought`,
`ref`); where a body's process comes from is in [How each body is made](processes.md). The view
`print_processes` lists the bodies with their process and says `printTab`: true in a 3D print project, or when a body is printed.
The chip of a body in the model tree changes it. `WorkspaceSwitch` shows the Print tab by that rule; when the last
printed body goes while Print is open, Model opens. The plates stay in the document and come back with the tab. A change of the
project type leaves every body its process, so the tab stays while a body is printed.

## Ways to lie (R-PRT-006)

1. The convex hull of the body's points (quickhull, `hull_sides()`); neighbouring hull triangles in one plane to 0.01 mm are one side.
2. A side is a candidate when a flat face of the body lies in it, the centre of mass projects inside it, the body fits the printer
   lying on it (when any way fits), and it is not the repeat of another (same contact, height, support area and finish).
3. For each: contact area, height, support area (below) and finish. Finish is the share of the surface sloping 1° to 30° from
   horizontal: under 5 % "smooth", to 20 % "fair", more "rough".
4. Recommended: least support, then better finish, larger contact, lower height (`better()`); the deciding one is said in a sentence
   ("Largest flat face down, no supports"). Up to six are given, in that order, best first.
5. Without a flat side (a ball), the three most stable resting positions, with "No flat side · expect supports".

`print_orient {body, face}` with a face number gives the candidate lying on that face (Pick a face). `set_orientation {body, down}`
keeps the chosen direction that points down on the body (`print_setup.bodies[].down`), one step of undo; it is a direction of the
body, so it stays when the body is edited, and packing uses it.

**OrientPanel** (`src/shell/orient_panel.cpp`) opens in the properties: the cards two to a row, each with the body standing on the
bed drawn from the front (`standingPicture()`), its finish, supports and height, the recommended one first with "✓ Recommended"
and the reason under them. Hovering or tabbing to a card shows the body so as a ghost in the view; a click marks a card; Use this,
Enter or a double click keeps it. Pick a face then a click on a flat face adds that face as the first card, marked. Esc closes and
keeps how the body lay.

## Supports (R-PRT-007)

`overhangs()` marks each downward triangle whose angle from vertical is more than the limit (the printer's `overhangLimit`, else 45°)
plus 0.5°, leaves out those within 0.05 mm of the bed, joins neighbours into areas and drops areas under 1 mm². An area with
another part of the same body below it suggests tree supports. `print_supports` gives, for each printed body lying as chosen (else as
recommended), its areas, their triangles and hatching lines 3 mm apart in the body's own coordinates.

**PrintSupports** (`src/shell/print_supports.cpp`) is a `ViewLayer` that draws them red: a translucent fill and the hatching lines,
placed with the body. The line in the properties reads "Supports needed: 2 areas" or "Supports: none needed", and the tree line
under it when it applies. Supports looks at the selected printed body, or at all of them when none is selected.

Each hatching line has its own edge number (`surfaceOf()` in `print_meshes.cpp`): `render::Body` keeps one line per edge number,
so lines sharing one would draw only the last.

## Packing (R-PRT-008)

`pack()` (`core/print/pack.cpp`) takes every copy of every printed body as it lies (its footprint after turning it down), sorts them
largest first, and places each on the first plate of its group where it fits, by the free rectangles left on the plate (MaxRects,
best short side fit), turned a quarter about Z when that fits better. Bodies keep 5 mm apart and from the edge (`PLATE_GAP`); a body
that fits only without the edge gap may use it. A group is one material, and one colour on a one-slot printer. A body too big for
the bed is left off with its reason. The order is fixed, so the same bodies give the same plates.

`print_pack` packs and returns the `packing` that `set_plates` keeps, one step of undo. The packing carries a fingerprint of the
bodies' shapes, orientations, slots and quantities (also one that changed by a placing in Assembly); `print_plates` reads it back and says `outOfDate` when the fingerprint no longer
matches. `move_on_plate {body, copy, x, y}` moves one copy (copies count from 1) and refuses a place off the bed or over another body.

**PrintPrep** (`src/shell/print_prep.cpp`) puts the tab's bar where the toolbar is, as high as the toolbar so that no region moves (R-TYPE-004): Orient, Supports,
Pack ▸ Auto, and Export 3MF, which opens the export dialog with 3MF and the printed bodies ([Export](export.md#3mf-for-a-slicer), #52).
A tool that cannot be used is grey with its reason in the tooltip ("Pick a printer first: …", "Select a body to print first").
Without a printed body the bar says "Nothing to print yet" with a button back to Model (in the bar: a line above the view would
move it, and one over the view would be an empty box where the renderer draws into the window). The properties have the supports line and
the quantity (1 to 999, `set_quantity`) of the selected body. **PlateStrip** (`src/shell/plate_strip.cpp`) shows the plates under the
view, the chosen one to scale with the bodies in their colours and a thumbnail "Plate 1 · PETG" for each in the line above it (the plate itself gets smaller in a short window, so that the view keeps its room); a body is dragged to another
place on its plate; when the model changed they are dimmed with "The model changed · Pack again". The bodies left off are listed
under them. The Bodies list of the filament panel ends each row with " · fits" or " · too big".

## Times

Measured with `print_benchmark` on a fast Mac (Apple silicon, optimised build), 2026-12-23:

| Case | Limit | Median | Slowest |
|---|---|---|---|
| Orientations of a body of 100,000 triangles (R-PRT-006 TC-5) | 2 s | 98 ms | 107 ms |
| A search stopped by a newer request | at once | 0.8 ms | — |
| Plates of 100 bodies, from their shapes (R-PRT-008 TC-5) | 5 s | 90 ms (first) | — |
| The same, packed again | 5 s | 1.2 ms | — |

`print_benchmark` is one of the programs of `tools/benchmarks.py`. Slower computers have not been measured.

## In the code

| File | What it does |
|---|---|
| `src/core/print/space.h` | Vector arithmetic, the turn that brings a direction down |
| `src/core/print/hull.h`, `hull.cpp` | The flat sides of the convex hull |
| `src/core/print/orient.h`, `orient.cpp` | Candidates, finish, the recommendation, overhangs |
| `src/core/print/lying.h`, `lying.cpp` | Printed bodies as triangles, how each lies, the JSON of placements and candidates |
| `src/core/print/orient_views.h`, `orient_views.cpp` | `print_orient`, `print_supports`, `set_orientation` |
| `src/core/print/pack.h`, `pack.cpp` | Packing pieces on plates |
| `src/core/print/plates.h`, `plates.cpp` | `print_pack`, `print_plates`, `set_plates`, `move_on_plate` |
| `src/core/print/process.h`, `process.cpp` | `set_process`, `print_processes` |
| `src/shell/print_prep.h`, `.cpp` | The tab's bar, the properties, packing beside the window |
| `src/shell/orient_panel.h`, `.cpp` | The cards of SCR-PRINT-02 |
| `src/shell/print_supports.h`, `.cpp` | The red hatching in the view |
| `src/shell/plate_strip.h`, `.cpp` | The plates under the view |
| `src/shell/print_meshes.h`, `.cpp` | Bodies as they lie, the hatching as lines, the pictures of the cards |

## Tests

| Test | What it checks |
|---|---|
| `tests/core/print_orient_test.cpp` | R-PRT-006 TC-1 to TC-3 (a box, a T, a picked face, the finish words, a ball), stopping; R-PRT-007 TC-1 and TC-2 (the 45° limit, a table, a C that wants trees) |
| `tests/core/print_pack_test.cpp` | R-PRT-008 TC-1 to TC-3 (a baseplate and bins, materials and colours, too big, the same twice), the smaller edge, kept and out of date, a body moved on its plate |
| `tests/core/print_process_test.cpp` | R-TYPE-010 TC-1 (the tab by process), refused commands, the orientation in the document |
| `tests/benchmarks/print_benchmark_test.cpp` | R-PRT-006 TC-5 and R-PRT-008 TC-5 |
| `tests/shell/print_prep_test.cpp` | R-TYPE-010 TC-1 and TC-2 (the tab comes and goes, the plates wait), R-PRT-006 TC-4 (a picked face stays down), R-PRT-007 TC-3 (the hatching and the tree line), R-PRT-008 TC-4 (dimmed until undone), R-PRT-009 TC-1 and TC-2 (the tools say why they wait, copies packed and kept) |
| `tests/shell/screens/print_tab.cpp`, `print_orient.cpp` | The screen states of SCR-PRINT-01 (one slot, empty, too big, overhangs, out of date) and SCR-PRINT-02 |

## Known limits

- **Pack variants** (R-PRT-008 C9) is still grey, although the [variant table](variants.md) is built: packing does not read its quantities yet.
- **Checked by printing:** nothing yet. The finish words, the 45° limit and the tree suggestion are worth a print at the space.
- The cards show the body from the front only; a body lying on a long side may be hard to read.
- Times were measured on a fast Mac only.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-23 | The page: the Print tab by process, orient, supports, packing (#50) |
| 2 | 2026-12-23 | Export 3MF opens the export dialog (#52) |
| 3 | 2026-12-25 | The process of a library part comes from its file (#66) |
| 4 | 2026-12-26 | The process has its own page, and stays when the project type changes (#74) |
| 5 | 2026-12-27 | Variants exist; Pack variants is still grey (audit, #371) |
| 6 | 2026-12-30 | The plates are out of date after a placing (#418) |
