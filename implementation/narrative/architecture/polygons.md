---
title: A polygon after it is drawn
---

# A polygon after it is drawn

How a polygon stays one after it is drawn: the sketch keeps a record of it, and the Polygon section in the right panel shows its number of sides, its width and its angle and changes them.
It realizes part of A-DOC-1 and A-UI-1, implements R-SKT-052 (since #265) and R-SKT-058 (since #338), and builds SCR-SKETCH-02 E8 with S5, S6, S8, S9, I4 and I7.
Drawing a polygon is on [Drawing in a sketch](sketch-drawing.md); the rules it gets are on [Rules of a sketch](sketch-rules.md). Corners keep their records in the same way: [Corners of a shape](corners.md).

## From a selected side to a new count

```mermaid
flowchart TD
  pick["A side or the construction circle is selected,<br/>no tool is on"] --> view["view sketch_polygon<br/><small>sides, width, angle, heldBy, centre, circle, lines, kept, rule, formula</small>"]
  view -->|"one polygon"| panel["PolygonPanel<br/><small>SCR-SKETCH-02.E8, between Name and Constraints</small>"]
  view -->|"none, or several"| hidden["no section"]
  panel -->|"Sides: Enter, leaving it, − or +, Up or Down"| ask["view sketch_polygon with sides<br/><small>how many rules would go</small>"]
  ask --> command["set_polygon_sides"]
  command -->|"3 to 64, whole"| step["with_sides(): the polygon drawn again, one undo step"]
  command -->|"anything else"| refused["A polygon has 3 to 64 sides"]
  panel -->|"Width"| width["SketchRules: change the diameter rule,<br/>or add one on the construction circle"]
  panel -->|"Angle: Enter, or leaving it changed; Turn"| turn["turn_polygon"]
  menu["Right-click on a side: Turn polygon…"] --> panel
  turn -->|"its rules allow it"| turned["turned(): the corners put at the new angle,<br/>solved, one undo step"]
  turn -->|"they do not"| why["The polygon can't turn to 20° around its centre.<br/>In the way: …"]
```

**The record.** `Sketch::polygons` holds, for each polygon the Polygon tool drew, its construction circle and the IDs of its sides in order. It is saved in the sketch's JSON as
`polygons` (`{"circle": …, "sides": [ … ]}`). `Draft::polygon` adds it when the polygon is drawn. Any other command that changes the drawing (`with_drawing`) drops the records whose lines or circle are gone, so a trimmed polygon stops being one.

**Finding a polygon.** `polygon_of()` takes the selected entities and returns the polygon they belong to: from a record when one names them (`kept`), and otherwise from the shape (R-SKT-052 C9). A shape counts as a polygon when its lines form one closed chain of equal lines with every corner on one construction circle; projects from before #265 have exactly that. A selection that touches two polygons, or anything that is not part of one, gives none.

**A new count.** `with_sides()` keeps the centre, the circle and the angle of the first corner and puts the corners again at equal angles on the circle. Sides that remain keep their IDs and their rules; new ones get new IDs and the equal-length, on-circle and coincident rules the tool adds; the rules on sides that are gone go with them, and the view says how many (`removes`) before the command runs. A polygon found from its shape gets a record on its first change. The command `set_polygon_sides` (`entity`: any line or the circle, `sides`) refuses a count that is not whole or is outside 3 to 64 with "A polygon has 3 to 64 sides", and a polygon whose corners are rounded or chamfered with "Set its corners to Sharp in the Corners panel before you change the number of sides". The circle is held while the new sides are solved, so the centre and width stay; when the other rules of the sketch cannot hold that way the sketch is solved without it, and when they cannot hold at all the change is refused with the solver's reason.

**The width.** It is the corner-to-corner width, the diameter of the construction circle. When a driving diameter dimension holds that circle, the field shows its formula (`rule`, `formula`) and a change goes to that rule; otherwise the field shows the circle as drawn, and a value adds a diameter rule. A radius dimension on the circle is not taken as the width rule. The field takes a number, a parameter or a formula as every size field does ([Parameters and formulas](parameters.md)).

**The angle.** It is the direction from the centre to the first corner, counter-clockwise from the sketch's x axis, from 0° to less than 360°. The command `turn_polygon` (`feature`, `entity`: any line or the circle, `angle`; `create` for parameters made on the way) turns the polygon to an angle; without `angle` it turns it by 180° divided by the number of sides, which is the button Turn. An angle that was given is held by a rule of the kind `angle` between the centre and the first corner, listed as "The start of Line 1 is at 30° around the centre of Circle 1", and changed or removed there like any size. `Kinds::turns()` tells it from the angle of a line or between two lines, which has a range of its own (more than 0°, less than 360°).

**Turned first, then solved.** The solver moves shapes as little as it can, so a new angle given to it alone may move the centre or land the polygon somewhere else. `turned()` therefore puts every corner at its new place first and then solves with the centre and the circle held; the result is refused when the solver has to move them, or when the rules fight. The refusal names the rule in the way. `lead()` does the same first step when the size changes in another way: from the list, from a parameter, or when the project is worked out again.

**What holds the direction.** `held_by()` looks whether the polygon can turn at all without its own angle size. When it cannot, it leaves out one rule after another until it finds the one without which it could, and gives that rule in the words of the list; when no single rule does it, it gives those that do together. The view passes this on as `heldBy`, and the panel then greys Angle and Turn. A corner on a locked point is different: the polygon could still turn if its centre moved, so nothing is grey, and an angle is refused because the centre has to stay.

**Turn and what holds the angle.** With a free angle, Turn only moves the corners. With a held one it writes the new number into the size, in the place of a parameter or a formula. A new count or width keeps the size, as the first corner keeps its ID.

**The panel.** `PolygonPanel` sits in the right panel above the Corners panel and below the Name field. `SketchPart::refresh()` tells it the open sketch, the selected entities and whether a tool is on; it reads the view again on every change of the project, so undo shows at once. The line under the fields keeps "1 rule on the removed sides was removed" or the refusal until the selection changes. The − and + buttons ("One side less", "One side more") take no focus, and Up and Down in the field step the count by one. Angle is a [size field](parameters.md) with the button Turn after it. Enter holds the angle that is shown even when it was not changed; leaving the field unchanged does nothing, so that a look at it adds no rule. `SketchConstrain::menuOpens` lets the panel add Turn polygon… to the right-click menu when a side of a polygon was clicked; it selects the polygon and puts the focus in Angle.

| File | What it does |
|---|---|
| `src/core/sketch/sketch.h` | `Polygon` (construction circle, sides) and `Sketch::polygons` |
| `src/core/sketch/polygons.h`, `polygons.cpp` | `polygon_of()`, `with_sides()`, the command `set_polygon_sides` and the view `sketch_polygon` |
| `src/core/sketch/polygon_turn.h`, `polygon_turn.cpp` | The angle: `angle_of()`, `angle_rule()`, `held_by()`, `turned()`, `lead()` and the command `turn_polygon` |
| `src/core/params/sizes.h`, `sizes.cpp` | The range of such an angle (`Kinds::turns()`), and `lead()` when a parameter changes it |
| `src/core/sketch/shapes.cpp` | `Draft::polygon` keeps the record |
| `src/core/sketch/sketch_json.cpp` | Reads and writes `polygons` |
| `src/shell/polygon_panel.h`, `polygon_panel.cpp` | The Polygon section (SCR-SKETCH-02.E8) |
| `src/shell/sketch_part.cpp` | Puts the section in the right panel, tells it the selection, and adds Turn polygon… to the right-click menu |

## Tests

| Test | What it checks |
|---|---|
| `sketch_polygon.*` | A new count around the same centre, width and first corner, one undo step; the record after save and open; rules on removed sides go and counts outside 3 to 64 are refused; a polygon from before found from its shape and an uneven chain not (R-SKT-052 TC-1 to TC-3). Turned about its centre, the range of the angle, the rule that is named, the refusal, a held angle through a new count, width, saving and a parameter (R-SKT-058 TC-3), Turn in the place of a formula, rounded corners |
| `viewport_polygon_test` | The same in the window: the section's place under Name, typing 8, +, Down and three undos; a formula in Width; the line about removed rules and the refusals; an older pentagon and an uneven chain. Turn polygon…, typing 30, Turn and two undos (R-SKT-058 TC-1); grey with the rule named, and an angle refused off a locked point (TC-2); Enter on the angle shown (TC-4) |
| `screens_test` | SCR-SKETCH-02.E8 in the state "a polygon", at every scale, and pictures of S8 in "a polygon held by a rule" |

## Known limits

- A polygon with rounded or chamfered corners keeps its count until its corners are set to Sharp.
- Sides of a polygon have no names such as "Bottom edge", which only a rectangle has, so the line reads "Held by: Line 1 is horizontal".
- The section shows one polygon; with sides of two polygons selected it is hidden.
