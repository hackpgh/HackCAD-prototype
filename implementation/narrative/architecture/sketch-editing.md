---
title: Changing a sketch
---

# Changing a sketch

How Fillet, Offset, Trim and Mirror change what is drawn, what happens to the rules, and why no number is given out twice. It realizes part of A-SOLV-1,
A-DOC-1 and A-UI-1, implements R-SKT-012, R-SKT-013 and C1 of R-SKT-014, and builds I8 and I13 to I16 of SCR-SKETCH-01. The tools that draw, the spline
among them, are on [Drawing in a sketch](sketch-drawing.md).

## One function for the preview and the change

```mermaid
flowchart TD
  bar["Toolbar, keys O and T"] --> edits["SketchEdits<br/><small>what is chosen, the stroke of Trim</small>"]
  view["Viewport<br/><small>clicks, drags</small>"] --> edits
  edits -->|"every move: view sketch_edit"| edit["sketch::edit()<br/><small>fillet, offset, trim, extend,<br/>mirror, add_point, remove_point</small>"]
  edits -->|"click or Enter: command edit_sketch"| edit
  edit -->|"works on a copy"| settle["settle()<br/><small>drops rules that do not hold,<br/>solves the whole sketch</small>"]
  settle -->|"no solution"| refused["Refused<br/><small>a sentence, the largest size that works</small>"]
  settle -->|fine| edited["Edited<br/><small>the new sketch, what is cut,<br/>how many rules were removed</small>"]
```

The view and the command take the same arguments: `feature`, `tool`, and as the tool needs them `entities`, `points`, `size` and `reach`. A refusal changes
nothing, and its sentence is what the hint bar or the field shows.

| File | What it does |
|---|---|
| `src/core/sketch/edit.h`, `edit.cpp` | `edit()`, and what the tools share: `drop()`, `holds()`, `settle()`, `largest()` |
| `src/core/sketch/fillet.cpp` (with `corner_build.cpp`, it ends its rules with `drop_repeated_joins()` of `sketch.cpp`), `offset.cpp`, `trim.cpp`, `mirror.cpp`, `spline_points.cpp` | One tool each; Extend is in `trim.cpp` |
| `src/shell/sketch_edits.h` | `SketchEdits`: what is chosen, what is marked, the hints, T and the drag of Trim. The highest [layer of the view](viewport.md#layers), so T comes before every other tool |

A further tool needs a function beside these, its name in `edit()` and in the schema, and a branch in `SketchEdits`.

## What each tool does

| Tool | How | Result |
|---|---|---|
| Fillet | A corner, then a click or a typed radius | An arc tangent to both sides with a radius dimension. The corner stays as a construction point that lies on both sides |
| Offset (O) | A shape or the selection, then a click or a typed distance | A copy beside the chain, tied by one rule and one dimension for the whole of it |
| Trim (hold T) | A click on a piece, or a drag across several | The piece goes, up to the nearest crossing on each side |
| Trim with Shift | The same, near an end | The end goes on to the next curve. Press T first: Shift and then T is [Tangent](sketch-rules.md#ways-to-a-rule) |
| Mirror | A selection or clicks and Enter, then a line | Copies tied by symmetric rules. With the original fully defined, nothing of the copy is free |

- **Offset:** a click takes all that is joined to the shape, and an outline can also be [reference geometry](sketches.md). Above 0 is outside an outline; for an open chain it is the side of the pointer.
  Pieces that shrink to nothing are left out. Where nothing would be left, the largest distance that works is found by halving and named.
- **Trim:** a line or arc whose middle goes becomes two pieces, of which the second has a new ID. A circle becomes an arc with a new ID. A curve that nothing
  crosses goes as a whole, a spline with its points. New ends get a rule that holds them on the curve they end at. A drag is one undo step. A [projected edge](projected-edges.md) goes as a whole, as it follows its source; a projected point cannot be trimmed.
- **Mirror:** in the command the line comes first, then what is mirrored. What ends on the line is used by both sides.
- While something is begun in another tool, T only says to end it with Esc first.

## What happens to the rules

A tool looks at the rules that name the shapes it changed. A rule that still holds where the geometry is now stays; the others are removed and counted, and
the hint bar says so: "2 rules no longer applied and were removed". Then the whole sketch is solved. If that has no solution, the tool refuses.

A fillet moves what it can to the construction point first: a length becomes the distance to that point, and a midpoint becomes a symmetric rule.

## Regions and numbers

A region is named by the IDs of the entities around it. Therefore a number that was removed must never come back (A-DOC-1 K5). `new_entity()` and `new_rule()` are the
only places that give one out. When the highest number is no longer among those that are left, the sketch writes it as `lastEntity` or `lastConstraint`. So a file
in which nothing was removed looks as before, and older files open unchanged. A tool that removes entities has to use `drop()`.

When trim or fillet changes which entities are around an area, its region gets another name. No feature uses regions yet; issue 29 has to decide what a feature does then.

## Tests

| Test | What it checks |
|---|---|
| `sketch_fillet.*`, `sketch_offset.*`, `sketch_trim.*`, `sketch_mirror.*` | Coordinates, rules, dimensions, what follows a change, and every refusal |
| `sketch_ids.*` | Numbers after removing, saving and opening; files from before |
| `sketch_commands.*` | The same through `hc_execute` and `hc_query`; undo and redo |
| `viewport_edit_test` | All of it in the window with clicks and keys. Needs a graphics device, no display |
| `closing_test` | The window closes while an edit has begun and while T is held |
| `screens_test` | SCR-SKETCH-01 while a corner, an offset and a trim are shown, at every scale and in every theme |

## Known limits

- **Sketch pattern** is not built (R-SKT-014.C2 to C8). It stays disabled and says so.
- **Splines and ellipses** cannot be offset, and not trimmed where something crosses them; the tool says so (R-SKT-013.C1 and C5). Only lines and arcs can be extended.
- **Changing a distance or radius later:** double-click its number and [type on the label](dimensions.md#typing-on-the-label), or use its menu ([Sizes with names](sketch-rules.md#sizes-with-names)).
- Where a line and an arc are tangent and the original of an offset changes so that they no longer are, the copy can open at that joint.
- The tools are not in the command search.
