---
title: Another sketch in the open one
---

# Another sketch in the open one

How a sketch is copied into the one that is open (Add to this sketch) or shown in it as a reference, as the code on `main` is built
(#62). It implements R-SKT-040 (the question) and R-SKT-041 (the reference), on the screens DLG-SKETCH-05, SCR-SKETCH-06 (E4, S5, I5)
and SCR-SKETCH-02 (E9, S7, I5, I6). In the code a reference of this kind is an **overlay**, since "reference" already names imported
meshes there.

## From a card to a reference

```mermaid
flowchart TD
  card["A sketch card in the Sketches tab"] -->|"dragged onto the canvas"| ask["OverlayCard: the question<br/><small>hovering a choice previews it</small>"]
  card -->|"selected: the two buttons under the list"| choice{"Which one?"}
  ask --> choice
  part["A library card"] -->|"dragged onto the canvas"| ask
  ask -->|"Esc, a click elsewhere, or the sketch changes"| none["Nothing"]
  choice -->|"Add to this sketch"| add["add_from_sketch<br/><small>ordinary shapes, rules and sizes</small>"]
  choice -->|"Show as reference"| show["show_overlay<br/><small>violet dashes, REF</small>"]
  show --> follow["follow_all() after every command:<br/>the reference moves with its source, then what is drawn follows"]
```

| File | What it does |
|---|---|
| `src/core/sketch/overlay.h` | What an overlay is made of: `Affine`, a plane seen from another; `shown()`, `put()`, `take_out()`, `copy_in()` and `joined()` |
| `src/core/attach/overlays.h` | Overlays in the model: `seen_from()`, where the other sketch lies; `follow_all()`; marking lost ones |
| `src/core/attach/overlay_commands.h` | The six commands and the view `sketch_overlay` |
| `src/core/library/sketch_shapes.cpp` | The commands and the view for [the shape of a library part](part-shapes.md#into-the-open-sketch) |
| `src/core/attach/follow.h` | `follow()`: how drawn shapes go along with fixed ones that move, shared with [projected edges](projected-edges.md) |
| `src/shell/overlay_card.h` | `OverlayCard`, the question (DLG-SKETCH-05) |
| `src/shell/sketch_overlays.h` | `SketchOverlays`: drops, previews, the menu of a reference, and carrying it with the pointer |
| `src/shell/overlay_panel.h` | `OverlayPanel`, the section References of the right panel (SCR-SKETCH-02.E9) |
| `src/shell/sketch_shelf.h` | The two buttons under the list, and dragging a card |

## Commands and view

| Command | Arguments | What it does |
|---|---|---|
| `add_from_sketch` | `feature`, `from` | Copies the other sketch's shapes, rules, sizes and formulas into this one |
| `show_overlay` | `feature`, `sketch` | Shows the other sketch as a reference |
| `place_overlay` | `feature`, `overlay`; optional `shift`, `rotation` (0 to 3 quarter turns to the left), `mirrored` | Moves, turns or mirrors it; what is left out stays |
| `hide_overlay` | `feature`, `overlay`, `hidden` | Hides or shows it; rules on it stay in force |
| `copy_overlay` | `feature`, `overlay`; optional `entities` | Makes all of it, or some shapes, ordinary shapes |
| `remove_overlay` | `feature`, `overlay` | Takes it out with the rules on it; drawn shapes stay where they are |

Each is one undo step. The view `sketch_overlay` (`feature`, `sketch`) gives what either choice would put into the sketch: `add` and
`reference`, or `refused` with the reason. The previews are drawn from it, so they show what the commands do.

## How it is kept

The open sketch holds a copy of the other sketch's shapes, with IDs of its own and the ID of the overlay on each. A rule names those
shapes as it names any other, so snapping, dimensions and the solver need no case for references: they are constants, as projected
edges are. The document keeps for each overlay the source's ID (and its name once it is lost), the shift, the turns, the mirroring, whether it is
hidden or lost, and which shapes were copied out of it.

After every command `follow_all()` compares each overlay with its source. When the source changed, or the face under one of the two sketches may have moved (`Changes`, #428), the shapes get their new places by
ID, and `follow()` lets the drawn shapes go along in steps shorter than the smallest distance, so that what was 5 mm outside an edge
stays outside. When the rules cannot hold there, the drawn shapes stay and the clash is shown as for any other rule.

**Where it lies.** `seen_from()` gives the source's plane seen square to the open sketch. Turning and mirroring go about the centre of
the source's outline, and the shift is added, so a moved reference still follows its source. Where the planes are not parallel, a
circle becomes an ellipse, an arc a spline through 17 points, and what is seen edge-on a line.

**Kept out of the part.** `regions()`, the exports, the axes and paths of the 3D steps, and named features skip the shapes of an
overlay. A reference is construction geometry as well, so whatever skips that skips it too.

**Refused.** A sketch that is built from the open one, also through others, cannot be shown in it ("Sketch 2 is built from this
sketch"): it would depend on itself. The same goes for the open sketch, an empty one, and one that is shown already and was not moved.

## A library part

An overlay may show [the shape of a library part](part-shapes.md) instead of a sketch (R-LIB-019). `Overlay::part` then says which: the part's ID and version, the size, the settings that differ, the side and whether the inner edges came along. `Overlay::sketch` is empty.
`show_part_shape` makes it; `place_overlay`, `hide_overlay`, `copy_overlay` and `remove_overlay` take it as any other. It differs in this:

- It follows nothing. `follow_all()` leaves it out, so a change in the library does not move it, and it is never lost.
- Its shapes are in the sketch. `placed_again()` moves, turns and mirrors those, without the library.
- It turns about the middle of the part, the point at 0,0 of its shape, and not about the middle of its outline.
- Its name is the part, the size and the side, such as "Hex nut (metric) M3, top".

**Lost.** When the source is deleted, the overlay is marked and its shapes stay. Undo brings the source back and the overlay follows
again.

## In the window

- The colour is `overlay` in `theme.h`, violet in each theme, and no other line has it. The word REF stands once at each reference.
- The question opens in the view where the card was dropped. It takes clicks beside it, which close it and do nothing else, and has no
  default: the focus is on the question, and the arrow keys go to a choice.
- **Move reference** holds the reference by its point nearest to the click. That point snaps to the points of other shapes and to the
  origin within 8 pixels.
- A sketch that shows a reference and nothing else is not removed as empty when it is finished.

## Tests

| Test | What it checks |
|---|---|
| `sketch_overlay.*` in `tests/core/sketch_overlay_test.cpp` | R-SKT-041 TC-1 to TC-6 and R-SKT-040 C5 without the screen: following, regions and DXF, copying lines out, hiding, turning, removing, loops, lost sources; planes at an angle |
| `viewport_overlay_test` | R-SKT-040 TC-1 to TC-4 and R-SKT-041 TC-2 and TC-7 in the window: the question by mouse and keyboard, the previews, the buttons, the violet, snapping, carrying, the menu, the panel. Needs a graphics device |
| `screens_test`, `appearance_test` | DLG-SKETCH-05, SCR-SKETCH-06 with a sketch open and SCR-SKETCH-02 with a reference, at every scale and in every theme |

## Known limits

- A reference has no number fields for its place: it is moved with the pointer.
- The reference is not drawn while no sketch is open.
- A published [library part](library.md) whose reference shows a sketch of another part keeps it as a lost reference.
