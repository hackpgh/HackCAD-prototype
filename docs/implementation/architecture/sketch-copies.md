---
title: The Sketches panel and copies of a sketch
---

# The Sketches panel and copies of a sketch

How the Sketches tab lists, filters and draws the sketches of a project, and how Use here ▸ Copy puts an independent copy of one on
a face, as the code on `main` is built (#61). It implements R-SKT-038 (the panel) and R-SKT-039 (a copy), on the screen SCR-SKETCH-06
and the flow FL-SKETCH-03; the copy and its placement are kept by A-DOC-1, the list is part of A-UI-1. With a sketch
open the same cards bring [another sketch into it](reference-overlays.md). Linked copies (S3, S4) are not built yet.

## From a card to a copy

```mermaid
flowchart TD
  view["view sketches<br/><small>parts, tags, uses, key</small>"] --> shelf["SketchShelf<br/><small>cards, filters, empty states</small>"]
  shelf -->|"Use here ▸ Copy"| face["SketchCopyMode: a click on a face<br/><small>askAboutFace(), as for a new sketch</small>"]
  face -->|"flat"| ghost["The ghost follows the pointer by its anchor<br/><small>snaps to the face; A, R, M</small>"]
  face -->|"no face, or it cannot carry one"| why["The hint row says why"]
  ghost -->|"click, OK or Enter"| copy["copy_sketch<br/><small>one undo step</small>"]
  ghost -->|Esc| nothing["No copy"]
```

| File | What it does |
|---|---|
| `src/core/attach/copies.h` | The commands `copy_sketch`, `place_copy` and `tag_sketch`, `uses_of()` for how often a sketch is used, and the view `sketches` |
| `src/core/sketch/placed.h` | `Placement`, `Rigid` and `moved()`: a sketch moved, turned in steps of 90° and mirrored as a whole; `outline_centre()` |
| `src/core/attach/projection.h` | `uses()`: whether a feature's settings name another one; the source a copy notes is no use |
| `src/core/attach/commands.h` | `attachment_problem()` and `attached_to_a_face()`, shared by `add_sketch` and `copy_sketch` |
| `src/shell/sketch_shelf.h` | `SketchShelf`, the Sketches tab (E1 to E3, E5, S1, S2), and `SketchThumbnails`, the cache of the pictures |
| `src/shell/sketch_copy_mode.h` | `SketchCopyMode`: Use here ▸ Copy from the click on a face to the copy (E6, I3) |
| `src/shell/sketch_placement.h` | `askAboutFace()`: what a sketch can lie on at a clicked point, for a new sketch and for a copy |
| `src/shell/model_tree.h` | The tab beside Parts, and Tags… in a sketch's right-click menu (SCR-MODEL-01.E2) |

## The list

`ModelTree` keeps the list of the sketches as before (renaming in place, Enter and Edit sketch open one, R-APP-028), and
`SketchShelf` around it reads the view `sketches` after every change: for each sketch its part, its tags, how often it is used and the
key of its drawing. A use is a step whose settings name the sketch, found by `uses()`; a copy notes its source in `copiedFrom`, which
is no use (R-SKT-039 C6). A sketch that is shown as a
[reference](reference-overlays.md) is used by the sketch that shows it. Linked instances (C2) do not exist yet.

Each card shows the picture, the name, the part and "Used n times", "Used once" or "Not used"; its accessible text reads "Case
openings, sketch in Case, used 3 times" (A1). The filters (E2) are the lists Part and Tag and the buttons Used and Not used, which
exclude each other; all that is chosen must match. When they leave nothing, "No sketch matches" and Clear filters show (S2); a project
without sketches shows "No sketches yet · Click a face and press S to draw one" (S1). Tags… asks for tags separated by commas and
stores them with `tag_sketch` as one undo step.

## The pictures

`SketchThumbnails` draws a sketch straight on, fitted into 160 × 110 (in pixels of the screen's ratio) and shows it at half that size
on the card. A picture is kept under the key of the sketch's drawing, an FNV-1a hash of its shapes that the core gives in the view, so a
changed sketch is drawn again once and the others never (C5); the cache forgets the sketches that are gone. A picture is drawn when its
card is painted, not for cards out of sight.

## Placing a copy

Use here ▸ Copy, under the list while a card is selected and no sketch is open, starts `SketchCopyMode`. The hint row asks for a
face; a click on one goes through `askAboutFace()` exactly as for a new sketch, so a face that cannot carry a sketch is refused with
the same reason. Then the hint row holds the bar E6: the list Anchor, Rotate 90°, Mirror and OK (it lies in the hint row because
widgets over the view were found unreliable in #250).

The anchors are the centre of the outline (the box around the shapes that are not only there to help), the centre of each circle,
arc and ellipse, each point, and the origin. The first one offered is the centre of the first circle or curve, so that holes are placed
by a hole, and the centre of the outline when the sketch has none.
The ghost is the source drawn with `placed.h`'s move, following the pointer by its anchor, and snaps to the face's edges, the ends of
their pieces, the centre of the box around the face and its origin. R turns by 90° anticlockwise, M mirrors left to right (before
the turn), A takes the next anchor. A click, OK or Enter sends `copy_sketch` with the source, the part, the attachment, the anchor,
the position, the turns and the mirroring; Esc ends without a command.

## In the core

`copy_sketch` makes a new sketch in the part, attached as `add_sketch` attaches one, and with the source's shapes, rules and
dimensions moved by `rigid_of()` of the placement. `moved()` turns a horizontal rule into a vertical one when the move turns across,
and a mirror swaps the ends of arcs, the sides of offsets and the lines of angles; the formulas of the dimensions are kept, so a
dimension `=hole_d` still reads `hole_d` (C8). Projected lines become ordinary lines locked in place. The placement is stored as five
fields (face, anchor, position, rotation, mirrored) in `placement`, and `place_copy` changes it later by moving the copy back to the
source's coordinates and out again (C5). The new feature notes `copiedFrom` with the source's ID and name (C7). Nothing links the two
afterwards (C6).

## Tests

| Test | What it checks |
|---|---|
| `sketch_shelf_test` | R-SKT-038 TC-1 to TC-4 and R-SKT-039 TC-1 and TC-5 in the window: the cards and their counts, the filters and Clear filters, one picture drawn again, Enter opens, the empty project; a copy turned and mirrored at a face's middle; Esc and one undo. Needs a graphics device, no display |
| `sketch_copy.*` in `tests/core/sketch_copy_test.cpp` | R-SKT-039 TC-1 to TC-4 without the screen: the moves, independence, a changed and saved placement, parameter names and locked projected lines; refusals; the view `sketches` with uses, tags and keys (R-SKT-038 C2, C4, C5) |
| `model_tree_rename_test` | R-SKT-038 TC-5: rename in place, Enter and Edit sketch; the menu of a sketch with Tags… |
| `screens_test`, `appearance_test`, `idle_test` | SCR-SKETCH-06 with the cards, while a copy is placed, empty and with no match, at every scale and in every theme |

## Known limits

- **R-SKT-038 C2:** linked instances are not built, so they are not counted.
- **SCR-SKETCH-06:** the card's picture does not grow under the pointer and a card can be dragged onto an open sketch but not
  onto a face; Use here ▸ Linked is grey; S3 and S4 come with linked copies.
- **R-SKT-039 C5:** `place_copy` has no control in the window yet: a placed copy can be changed only by the command.
- Picking an anchor by clicking it on the ghost is not built: the list and A choose it.
