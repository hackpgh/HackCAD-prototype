---
title: The shape of a library part
---

# The shape of a library part

How the core works out what a library part looks like from the top, the front or the side, as a shape for a sketch with rules and sizes of its own (#339).
It implements R-LIB-018 (F-SKT-13) and is the work of A-KERN-1, A-LIB-1 and A-SOLV-1.
There is nothing to see of it in the window yet: bringing the shape into the open sketch is R-LIB-019 (#340).
The parts are on [Library parts and the Library rail](library.md), the rules on [Rules of a sketch](sketch-rules.md).

## From a part to a shape

```mermaid
flowchart TD
  part["library::Part, size, settings"] --> built["side_part()<br/><small>the solid and the model of the part, built once</small>"]
  built --> hlr["kernel::hidden_lines()<br/><small>the seen edges from one side</small>"]
  hlr --> strokes["strokes_of()<br/><small>outline.cpp: one stroke for each line, circle, arc or curve,<br/>the outer outline apart from the edges inside</small>"]
  strokes -->|"nothing closed"| none["Refusal: … has no closed outline from this side."]
  strokes --> own["Shape::take_from()<br/><small>closed chains of the part's own sketches,<br/>with their rules, sizes and polygons</small>"]
  built --> own
  own --> held["sketch::held_shape()<br/><small>shape_rules.cpp: rules for the rest</small>"]
  held --> shape["SideShape: the sketch, its middle, held as one or not"]
  held -->|"the part's own rules do not hold it"| plain["again, with no rule of the part"]
  plain --> shape
  plain -->|"nor these"| refused["Refusal: … has an outline from this side that no rules hold together."]
```

**To use it.** `library::side_part(part, size, settings)` builds the part, which takes most of the time, and `library::shape_from(built, side, inner_edges)` gives the shape from one side; both give a `core::Refusal` with a sentence for people when they cannot.
A `SideShape` has the `sketch` (entities, rules with their sizes as numbers, polygons), the `middle`, which is the point of it at 0,0, and `held_as_one`. `SidePart::name` is the part and its size, such as "Hex nut (metric) M3". `sketch::joined()` puts such a sketch into another one, as it does for [a reference](reference-overlays.md).
The shape is a copy at true size with no clearance added. Nothing in it points back to the library.

**The sides.** Top looks against the z axis of the part's frame, front along its y axis and side against its x axis. A part whose working side points down in its own frame says `"top": "below"` in its file (M-LIB-1 F15) and is seen from below for its top. The three stepper motors do, since their shafts go through the seat into the host.
From the top the part's axis is at 0,0; from the front and the side it is the middle of the extent. A circle, an arc or a point that is there is taken as the middle; otherwise a construction point is added and tied to the shape.

**The outline.** The seen edges, the smooth ones too, are drawn into a sketch, and its regions fill the silhouette. What has a region on one side only is the outer outline, so a through hole is not part of it; the rest is inside. Edges between faces that join smoothly close the silhouette but are not given as inner edges. Pieces on one line or one circle are joined, and what lies on the outline is not given a second time inside. An outline narrower or lower than 0.01 mm counts as none.

**The part's own sketches.** Every sketch of the part that lies square to the look is laid over the strokes. A closed chain whose curves match them within 0.0001 mm comes in with its entities, its rules and, for a nut, its polygon, so that its [Polygon section](polygons.md) works. Construction lines and points come along when a rule ties them to it. Rules that hold a sketch to its axes, to its origin or in place stay behind, as the shape must be free to move and turn. Formulas become numbers.

**Rules for the rest.** `held_shape()` lists every rule that holds in the drawing, in the order in which people would choose: ends that meet, tangents, one centre, on one line, parallel, square, equal, one size for each radius and length, then distances from the longest lines. `sketch::independent()` goes through the list and keeps a rule only when it says something new, and stops when three freedoms are left. No rule is `horizontal` or `vertical`: these would fix the angle. Circles about one centre and nothing else have two freedoms, since turning them changes nothing.

**Held as one.** Splines and ellipses take no sizes that would hold them, so distances between their points keep the form, and `held_as_one` says so. No built-in part needs this. The tests make parts that do, such as a round bar that leans.

| File | What it does |
|---|---|
| `src/core/library/side_shape.h`, `side_shape.cpp` | `side_part()`, `shape_from()`, the sides and their names, and what comes from the part's sketches |
| `src/core/library/outline.h`, `outline.cpp` | `strokes_of()`: the outer outline and the edges inside from the seen edges |
| `src/core/sketch/shape_rules.h`, `shape_rules.cpp` | `held_shape()`: rules for a drawing that has none, or too few |
| `src/core/sketch/solver.h`, `gcs_model.cpp` | `independent()`: the rules that say something the ones before them do not |
| `src/core/library/part.h`, `part.cpp` | `Part::seen_from_below`, read from and written to `"top": "below"` |

## Tests

| Test | What it checks |
|---|---|
| `side_shape.*` in `tests/core/library/side_shape_test.cpp` | A hex nut M3 from three sides (R-LIB-018 TC-1); a NEMA 17 without and with inner edges, and a part with no outline (TC-2); a point of the shape is dragged and the form stays; a leaning bar is held as one |
| The test of every built-in part in the same file | 40 parts, smallest and largest size, three sides: the extent is that of the body within 0.01 mm, three freedoms (two for circles about one centre) and no repeated rule (TC-3) |
| `tests/core/sketch_shape_rules_test.cpp` | `held_shape()` alone: a slot, circles about one centre, an ellipse; `independent()` |
| `tests/core/hidden_lines_test.cpp` | The seam of a cone that was joined to a body is not a seen edge |

## Known limits

- The profile C-beam 40 × 80 from the top takes about 0.2 s, and 0.5 s with its inner edges. The other parts take a few hundredths of a second or less.
- A motor that a project kept before #339 has no `top` in its copy and is seen from above, the side without the shaft.
- Of parts with splines or ellipses only those that the tests make have been tried, as no built-in part has such an outline.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-25 | The page: a library part as a shape with rules, from three sides (#339) |
