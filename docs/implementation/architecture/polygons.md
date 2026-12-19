---
title: A polygon after it is drawn
---

# A polygon after it is drawn

How a polygon stays one after it is drawn: the sketch keeps a record of it, and the Polygon section in the right panel shows its number of sides and its width and changes them.
It realizes part of A-DOC-1 and A-UI-1, implements R-SKT-052, and builds SCR-SKETCH-02 E8 with S5, S6 and I4 (since #265).
Drawing a polygon is on [Drawing in a sketch](sketch-drawing.md); the rules it gets are on [Rules of a sketch](sketch-rules.md). Corners keep their records in the same way: [Corners of a shape](corners.md).

## From a selected side to a new count

```mermaid
flowchart TD
  pick["A side or the construction circle is selected,<br/>no tool is on"] --> view["view sketch_polygon<br/><small>sides, width, centre, circle, lines, kept, rule, formula</small>"]
  view -->|"one polygon"| panel["PolygonPanel<br/><small>SCR-SKETCH-02.E8, between Name and Constraints</small>"]
  view -->|"none, or several"| hidden["no section"]
  panel -->|"Sides: Enter, leaving it, − or +, Up or Down"| ask["view sketch_polygon with sides<br/><small>how many rules would go</small>"]
  ask --> command["set_polygon_sides"]
  command -->|"3 to 64, whole"| step["with_sides(): the polygon drawn again, one undo step"]
  command -->|"anything else"| refused["A polygon has 3 to 64 sides"]
  panel -->|"Width"| width["SketchRules: change the diameter rule,<br/>or add one on the construction circle"]
```

**The record.** `Sketch::polygons` holds, for each polygon the Polygon tool drew, its construction circle and the IDs of its sides in order. It is saved in the sketch's JSON as
`polygons` (`{"circle": …, "sides": [ … ]}`). `Draft::polygon` adds it when the polygon is drawn. Any other command that changes the drawing (`with_drawing`) drops the records whose lines or circle are gone, so a trimmed polygon stops being one.

**Finding a polygon.** `polygon_of()` takes the selected entities and returns the polygon they belong to: from a record when one names them (`kept`), and otherwise from the shape (R-SKT-052 C9). A shape counts as a polygon when its lines form one closed chain of equal lines with every corner on one construction circle; projects from before #265 have exactly that. A selection that touches two polygons, or anything that is not part of one, gives none.

**A new count.** `with_sides()` keeps the centre, the circle and the angle of the first corner and puts the corners again at equal angles on the circle. Sides that remain keep their IDs and their rules; new ones get new IDs and the equal-length, on-circle and coincident rules the tool adds; the rules on sides that are gone go with them, and the view says how many (`removes`) before the command runs. A polygon found from its shape gets a record on its first change. The command `set_polygon_sides` (`entity`: any line or the circle, `sides`) refuses a count that is not whole or is outside 3 to 64 with "A polygon has 3 to 64 sides", and a polygon whose corners are rounded or chamfered with "Set its corners to Sharp in the Corners panel before you change the number of sides". The circle is held while the new sides are solved, so the centre and width stay; when the other rules of the sketch cannot hold that way the sketch is solved without it, and when they cannot hold at all the change is refused with the solver's reason.

**The width.** It is the corner-to-corner width, the diameter of the construction circle. When a driving diameter dimension holds that circle, the field shows its formula (`rule`, `formula`) and a change goes to that rule; otherwise the field shows the circle as drawn, and a value adds a diameter rule. A radius dimension on the circle is not taken as the width rule. The field takes a number, a parameter or a formula as every size field does ([Parameters and formulas](parameters.md)).

**The panel.** `PolygonPanel` sits in the right panel above the Corners panel and below the Name field. `SketchPart::refresh()` tells it the open sketch, the selected entities and whether a tool is on; it reads the view again on every change of the project, so undo shows at once. The line under the fields keeps "1 rule on the removed sides was removed" or the refusal until the selection changes. The − and + buttons ("One side less", "One side more") take no focus, and Up and Down in the field step the count by one.

| File | What it does |
|---|---|
| `src/core/sketch/sketch.h` | `Polygon` (construction circle, sides) and `Sketch::polygons` |
| `src/core/sketch/polygons.h`, `polygons.cpp` | `polygon_of()`, `with_sides()`, the command `set_polygon_sides` and the view `sketch_polygon` |
| `src/core/sketch/shapes.cpp` | `Draft::polygon` keeps the record |
| `src/core/sketch/sketch_json.cpp` | Reads and writes `polygons` |
| `src/shell/polygon_panel.h`, `polygon_panel.cpp` | The Polygon section (SCR-SKETCH-02.E8) |
| `src/shell/sketch_part.cpp` | Puts the section in the right panel and tells it the selection |

## Tests

| Test | What it checks |
|---|---|
| `sketch_polygon.*` | A new count around the same centre, width and first corner, one undo step; the record after save and open; rules on removed sides go and counts outside 3 to 64 are refused; a polygon from before found from its shape and an uneven chain not (R-SKT-052 TC-1 to TC-3) |
| `viewport_polygon_test` | The same in the window: the section's place under Name, typing 8, +, Down and three undos; a formula in Width; the line about removed rules and the refusals; an older pentagon and an uneven chain |
| `screens_test` | SCR-SKETCH-02.E8 in the state "a polygon", at every scale |

## Known limits

- A polygon with rounded or chamfered corners keeps its count until its corners are set to Sharp.
- The section shows one polygon; with sides of two polygons selected it is hidden.
