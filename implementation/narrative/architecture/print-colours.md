---
title: Colours and filaments
---

# Colours and filaments

How a body and a face get a filament slot, how the Print tab shows the filaments with their grams and draws everything in its colour,
as the code on `main` is built (#49). It implements R-PRT-004 (a slot per body and face) and R-PRT-005 (the filament list with grams)
on the screen SCR-PRINT-01 (E2, E3, S5, I2, I3, A1, A2). The slot map is the work of A-DOC-1 and A-NAME-1, the estimate of A-PRT-1,
the colours of A-REND-1.

## The slot map

```mermaid
flowchart TD
  doc["print_setup in the document<br/><small>filaments: slot, material, colour<br/>bodies: body, slot, quantity, faces</small>"]
  cmds["set_slot · set_filament · set_quantity<br/><small>core/print/slot_commands.cpp</small>"] --> doc
  doc --> view["view slot_map<br/><small>core/print/slots.cpp</small>"]
  printer["the project's printer<br/><small>slots: 1 or 4</small>"] --> view
  view --> panel["FilamentPanel<br/><small>Filaments and Bodies lists</small>"]
  view --> mode["PrintColours<br/><small>colours in the 3D view</small>"]
  panel -->|"drag, menu, keys 1–9"| cmds
  mode -->|"drop on a body or face"| cmds
```

The document keeps only what differs from the default: a body in slot 1, printed once, with no face of its own has no entry, and a slot
nobody chose holds white PLA (`DEFAULT_MATERIAL`, `DEFAULT_COLOUR` of `slot_store.h`). Fields this HackCAD does not know are kept, so an
older or newer project opens unchanged.

- `set_slot {body, slot}` gives a body its slot (1 to 99); with `face` (the number of a face in the 3D view) it gives that face a slot
  of its own, kept by its persistent name (`attach::clicked_face()`, A-NAME-1), and slot 0 takes the face's slot away.
- `set_filament {slot, material, colour}` sets what a slot holds; the material must be one of the list and the colour `#RRGGBB`.
- `set_quantity {body, quantity}` sets how many of a body are printed (1 to 999); the quantity field of the Print tab sends it (#50).

Until a quantity is set, a body is printed as often as its part is placed in Assembly ([the count of the parts list](bill-of-materials.md#one-count-for-every-list)), and at least
once. Four placed feet are four copies and four times the grams. The Print tab is for what the member wants to print now, so a number that was set stays, and a printed part that is
not placed, such as a test piece, stays with one. The line below the field says "As placed in Assembly: 4", "Assembly needs 4" or "Not counted in Assembly". Setting the number that
Assembly needs lets the quantity follow the placings again.

Each is one command, so each is one step of undo.

The view `slot_map` gives, for every printed body (references and merged bodies are left out), its slot, colour, quantity, grams of one,
the faces with a slot of their own found again after the rebuild (`faces`), those found only by a guess (`toCheck`, drawn in the body's
colour until clicked again) and how many are lost. A body in a slot the printer does not have gets the message "slot 3 is not on this
printer" (R-PRT-004 C4); the slot is kept, and comes back without a message when a printer with that slot is chosen. A lost face's slot
stays in the file and is neither drawn nor counted; the body is named in `notes`, which the panel shows under the lists.

## Grams

`grams(volume, area, density)` is R-PRT-005 C3: the skin is `min(V, A × 1.2 mm)`, plus 15 % of the rest, times the density. Volume and
area come from `kernel::measure()` of the body's shape. A body counts wholly in its own slot, times its quantity. The densities are those
R-PRT-005 gives as starting values (PLA 1.24, PETG 1.27, ABS 1.04, ASA 1.07, TPU 1.21 g/cm³), and the source of each says so; they still
need checking against the makers' data sheets. "about 34 g" and "under 1 g" are written by the panel, so that they can be translated.

## The Print tab

`PrintColours` (`src/shell/print_colours.cpp`) is a `ViewLayer` (`Rank::PrintColours`) and a `WorkspaceMode` without a tool, working in
3D print projects on the Print tab. It asks for `slot_map` once for each row of changes, as `BedLine` does, and never while a rebuild
runs. It gives the renderer a colour for each body (`View::colours`) and for each face with a slot of its own (`View::face_colours`,
drawn over the body by `renderer_pen.cpp`). It also watches drags over the 3D view: a filament dragged over a listed body outlines it
(with Shift, the face under the pointer) and a drop sends `set_slot`; a right-click on a body selects it and opens the slot menu.

`FilamentPanel` (`src/shell/filament_panel.cpp`) stands at the top of the panel on the right:

- **Filaments** (E2): a row per slot of the printer, and a slot above them that a body still uses: number, swatch, material and the
  grams. A click on the swatch opens the colour picker; dragging it carries the slot (`application/x-hackcad-filament-slot`).
- the one-colour note (S5) in amber when the printer has one slot and bodies use several;
- **Bodies** (E3): name, slot and quantity, and the message of a slot the printer lacks. Arrows move; 1 to 9 give the selected body
  that slot (A2). The keys work only in the list, since 1 to 7 in the 3D view are the standard views. Right-click opens the slot
  menu, each slot as its swatch with "3 · PLA" (I3): colours have no names, so the number and material name it (A1).

Selecting a body in the list selects it in the model and the other way round.

## In the code

| File | What it does |
|---|---|
| `src/core/print/slots.h`, `slots.cpp` | The materials, `printed_volume()`, `grams()`, `about_grams()`, the view `slot_map` |
| `src/core/print/slot_store.h`, `slot_store.cpp` | How the slot map lies in the document: `list_of()`, `entry_of()`, `store_entry()`, `printer_slots()` |
| `src/core/print/slot_commands.cpp` | `set_slot`, `set_filament`, `set_quantity` |
| `include/hackcad/hc_schema.json` | The commands, the view and `print_setup` |
| `src/render/renderer.h`, `renderer_pen.cpp`, `render_support.cpp` | `FaceColour` and `View::face_colours`, drawn over the bodies |
| `src/shell/filament_panel.h`, `.cpp` | `FilamentPanel`, `FilamentSwatch`, the slot menu |
| `src/shell/print_colours.h`, `.cpp` | `PrintColours`: the colours in the view, drag and drop, the right-click menu |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/print_slots_test.cpp` | A face keeps its slot through an edit and loses it with the text (R-PRT-004 TC-1), fewer slots lose nothing, saved and reopened (TC-2), face slots taken back; grams of a cube and a plate (R-PRT-005 TC-1), totals following slot and quantity (TC-2), the words |
| `tests/shell/print_colours_test.cpp` | Drag, menu and key colour three bodies, the pixels have their slots' colours, three undos take them back, Shift colours a face (R-PRT-004 TC-3); "about 5 g" and the one-colour note (R-PRT-005 TC-3) |
| `tests/shell/screens/print_tab.cpp` | SCR-PRINT-01 in the screen tests: the mockup's project and the state "one slot" |
| `tests/core/walks/print.h`, `tests/core/examples/print.h` | The commands and the view in the walks and the examples of the schema test |

## Known limits

- **Colour reaches a file only by 3MF** ([Export](export.md#3mf-for-a-slicer), #52); STL has none. Faces over slot 16 keep
  their body's slot there.
- **The densities** are R-PRT-005's starting values, not checked against data sheets.
- **The Bodies list** ends each row with " · fits" or " · too big" from the bed check (#50); the quantity is set in the properties of
  the selected body, not in the list.
- **Layout:** the lists are in the right panel, not the left as in the mockup; the printer chip of SCR-PRINT-01 is not built; its toolbar and
  plates are ([print preparation](print-preparation.md), #50).
- A face found again only by a guess is drawn in its body's colour until its slot is set again.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-23 | The page: filament slots of bodies and faces, the filament list with grams, the colours on the Print tab (#49) |
| 2 | 2026-12-23 | The quantity is sent; fits and too big in the Bodies list (#50) |
| 3 | 2026-12-23 | Colour reaches a file by 3MF (#52) |
| 4 | 2026-12-30 | The quantity starts from the placings in Assembly (#418) |
