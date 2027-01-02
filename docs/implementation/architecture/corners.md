---
title: Corners of a shape
---

# Corners of a shape

How the corners of a closed shape are rounded, chamfered or left sharp in groups. Each group has one size. The work is done by the Corners panel in the Properties and by small letters beside the corners in the view.
It realizes part of A-SOLV-1 and A-UI-1, implements R-SKT-034 to R-SKT-036, and builds SCR-SKETCH-03 (since #26). It also builds the row of a group in the list of rules of SCR-SKETCH-02 (S4).
How sizes are drawn is on [Dimensions of a sketch](dimensions.md). The rules are on [Rules of a sketch](sketch-rules.md).

## From a click to corners

```mermaid
flowchart TD
  pick["A line of a closed shape is selected,<br/>no tool is on"] --> view["view sketch_corners<br/><small>corners, groups, presets, whether a size fits</small>"]
  view --> panel["CornersPanel<br/><small>SCR-SKETCH-03, above the rules</small>"]
  view --> badges["SketchCorners<br/><small>a badge beside each corner (E6)</small>"]
  panel -->|"preset, own, join, corner+to, group+finish/value"| command["set_corners"]
  badges --> command
  command -->|"fits"| step["build_corners(): one undo step"]
  command -->|"too large"| refused["Refused, with the largest that fits"]
```

The panel and the badges change nothing themselves. Both work on one `SketchCorners`, which sends `set_corners` and reads the view again. A script gets the same corners from the same arguments.

| File | What it does |
|---|---|
| `src/core/sketch/sketch.h` | `Finish` (round, chamfer, sharp); `Corner` (its point, the lines in and out, its piece, its help arc, its group); `CornerGroup` (letter, finish, size, rule, largest); `Sketch::corners`, one entry for each shape whose corners were set |
| `src/core/sketch/corners.h` | `find_corners()`: the closed shape of a line, with at least three corners. `presets()`, `corner_names()`, `where()`, `misfit()`, `build_corners()`, `flatten_corners()`, `refit_corners()` |
| `src/core/sketch/corner_room.h`, `corner_build.cpp` | How much of each side the corners take, and the shape built again from its corner points |
| `src/core/sketch/corner_commands.h` | The command `set_corners`, the view `sketch_corners`, `with_corners()`, and `corner_step()` |
| `src/shell/sketch_corners.h` | `SketchCorners`: the corners that are read, the corners that are chosen, the changes, and the badges as a `ViewLayer` |
| `src/shell/corners_panel.h` | `CornersPanel`: the map, the chips, the rows of the groups, Own value and Make equal |

## In the document

A corner is a place where two lines meet. The round or chamfer between those lines is its piece. Arcs that join lines in some other way, such as the ends of a slot, are not corners. `find_corners()` follows the lines and arcs from the selected entity. It returns `open` for an outline that does not close, and `none` for a circle or a shape with fewer than three corners.

A group is **one radius dimension** on one of its corners, plus **equal rules** from that corner to each other corner of the group (R-SKT-034 C1). The distance of a chamfer is the radius of a construction arc about its corner point, so a chamfer is measured in the same way as a round. Sharp corners have neither.
`build_corners()` always builds a shape again from its corner points: it removes the old pieces, dimensions and rules, and draws the new ones. So a change of the groups is one undo step and leaves nothing behind.
A corner that had a piece of the same kind before gets one with the same ID, also when the shape was made sharp for the change in between (R-SKT-034 C10, since #455). The names of the regions are made from these IDs, so a body finds its outline again. A corner never takes the ID of another corner.

## The command `set_corners`

| Arguments | What changes |
|---|---|
| `preset`: `all`, `top_bottom`, `left_right`, `diagonals`, `each` | The groups. A shape with four corners has all five presets; any other shape has `all` and `each` (R-SKT-034 C3) |
| `own`: a corner | That corner gets a group of its own |
| `join`: corners | They join the group of the first one (Make equal) |
| `corner` and `to`: a letter | One corner moves into that group |
| `group` with `finish` and/or `value` | How the group ends and its size. `value` takes a number, a formula or `=name`; `create` makes new parameters, as in other fields. A value of 0 makes the corners sharp |

Every change goes through `misfit()` first. Two corners may share all of a side between them, but no more. A size that does not fit is refused with the words "Too large: the corners take more than their side", together with the largest size that fits, rounded down to the step the project shows (`corner_step()`), and the corners and sides it would touch (R-SKT-036 C1 to C3).

## When the sketch changes

- **A change of a line.** `with_sketch()` runs every change of the sketch through `with_corners()`. If the corners get in the way, the change is made to the shape with sharp corners (`flatten_corners()`), and the corners are built again with `refit_corners()`. Each group keeps its size where it fits. Where it does not fit, it takes the largest size that does, and the group keeps `largest`: its row says "Largest that fits", and its badges are red (R-SKT-036 C5).
- **A change of a parameter.** `with_sizes()` sends the new sizes through the same `with_corners()` (since #455). Where the corners fit, the sketch is solved as it is, so rules on an arc of a corner stay, such as a hole on its centre. Before #455 the shape was made sharp with the new sizes but the old lines, which removed the dimensions as no longer true.
- **What is accepted from the solver.** `corners_fit()` looks at the room on each side, and whether each corner still cuts off the inside of the shape. After a very large change the solver can meet all rules with an arc on the far side of its corner; then the shape is made sharp and its corners are built again.
- **A body without its region.** When corners take a whole side, the outline has one piece less, and a step made from it does not find its region. Its reason then says that the corners are larger than fits (`corners_limited()`, R-SKT-034 C11).

## In the window

- **Badges (E6).** `SketchCorners` draws a disc of 16 px with the letter of the group, 13 px outside each corner. It does this only while the shape is selected and no tool is on (`SketchMode` calls `setActive()`), so the view stays quiet while drawing. The colours: A blue, B green, then orange, purple, brown and dark red, and round again (`cornerColour()`, R-SKT-035 C7). A corner that does not fit is red; a chosen corner has a ring. The badges take the same clicks as the map: a click chooses a corner, Shift adds one, Alt gives it a group of its own, and a badge dropped on another badge joins that group.
- **The panel.** `SketchPart` puts `CornersPanel` into the Properties with `insertWidget()`, just above the rules. It is shown while a sketch is open and a closed shape is selected; for an open outline it only says "Close this outline to set its corners".
  - The map (E1) is 84 px high, with a 20 px button for each corner.
  - The chips of the presets (E2) stand in two columns.
  - Each group has one row (E3). The row has its letter, where its corners are, Round, Chamfer or Sharp (E4), and the size field (E5).
  - Own value is offered while one corner is chosen and it shares its group. Make equal (E7) is offered while two or more corners are chosen.
  - A refusal is said under the field, with a button that takes the largest size that fits.
- **The list of rules (SCR-SKETCH-02 S4).** The radius and the equal rules of a group make one row, such as `Corners A (top) equal · R = r_corner`, or `Corners B (bottom) equal · chamfer = 3 mm` for a chamfer (`words.cpp`). The width and the height of the shape are measured from corner point to corner point (R-SKT-034 C8). The bin of that row removes nothing. It selects the shape and puts the focus on the group's Round, Chamfer or Sharp in the panel (`RuleList::cornersWanted`, `CornersPanel::askAbout()`).
- **Keys and names.** The corner buttons and the rows are in the tab order. Each corner says, for example, "Top right corner, group C, 4 mm" (R-SKT-035 C9).

## Tests

| Test | What it checks |
|---|---|
| `sketch_corners.*` in `tests/core/sketch_corners_test.cpp` | R-SKT-034 TC-1, TC-2, TC-3, TC-5 and C7, R-SKT-035 TC-4, R-SKT-036 TC-1 to TC-4: the handheld outline step by step, round, chamfer and sharp, an L with two presets and six corners, one undo step, too large refused with what fits, a whole side, a triangle in a project of two decimals, a later size that makes a group wrong, open outlines and circles, one row in the list of rules |
| `sketch_corners_kept.*` in `tests/core/sketch_corners_kept_test.cpp` | R-SKT-034 TC-6 to TC-8: a body with rounded and with chamfered corners follows its parameters, with undo, redo, saving and opening; no room for the corners and room again; widths from 17 to 1000 mm in any order; a hole on the centre of a corner |
| `viewport_corners_test`, partly also at 200 % | R-SKT-035 TC-1 to TC-5, R-SKT-036 TC-1, R-SKT-034 TC-4: groups on the map and with the badges, letters and colours, open outlines and circles, keys and names, the refusal in the panel, one row for each group. Needs a graphics device, no display |
| `screens_test` | SCR-SKETCH-03 E1 to E5, E7 with two corners chosen, and pictures of a size that is too large and of an open outline |
| `sketch` example and walk | `set_corners` and `sketch_corners` in `tests/core/examples/sketch.h` and `tests/core/walks/sketch.h` |

## Known limits

- **Another finish makes another piece.** Round to Chamfer or Sharp gives the corner another arc or line, so a body made from the outline has to be given its region again.
- **Rules on an arc of a corner** are lost when the corners are built again: with every change in the Corners panel, and when a change leaves too little room. They stay while a size changes and the corners fit.
- **Projects that lost a dimension or a region** to the fault of #455 are opened as they were saved. Nothing is repaired: the dimension or the region has to be set again.
- **The line that names the corners** is cut off for a hexagon (queued, #350).
- **Letters.** A group of corners and a set of equal sizes ([two styles](dimensions.md#two-styles)) may both have the letter A.
- **Colours.** The sixth colour, dark red, is close to the red of a corner that does not fit.
- **Badges** can touch the labels of the sizes near a corner; they do not move out of their way.
- **The screen check** does not look at the badges (E6), as they are drawn in the view and are not widgets.
- **Shapes of other kinds than four corners** (S2) are tested in the core only, with an L.
- **A size set by a script** that is too large is refused, but the field in the panel keeps showing the size the group has.
- **Corners rounded with the Fillet tool** are read as they are drawn: each fillet is a group of its own, and the sharp corners are one group. They are built again only when a group is changed.
