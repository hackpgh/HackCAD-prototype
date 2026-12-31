---
title: Drawing in a sketch
---

# Drawing in a sketch

How the drawing tools make a shape out of clicks and typed sizes, how the rules are found that a shape gets by itself, and how closed outlines become
regions. It realizes part of A-SOLV-1, A-DOC-1 and A-UI-1, implements R-SKT-008 to R-SKT-011 and the spline of R-SKT-012, and builds the toolbar, the value
fields, the marks of automatic rules, the shading and the crossing of SCR-SKETCH-01. The tools that change what is drawn are on [Changing a sketch](sketch-editing.md). What holds the shapes, and its marks, are on [Rules of a sketch](sketch-rules.md). How a sketch is opened is on
[Sketches on planes and faces](sketches.md), how it is solved on [Sketch solver](sketch-solver.md).

## From a click to a shape

```mermaid
flowchart TD
  view["Viewport<br/><small>clicks, drags, keys</small>"] --> mode["SketchMode"]
  mode -->|"a tool is on"| tools["SketchTools<br/><small>the shape being drawn</small>"]
  mode -->|"no tool"| picks["SketchPicks<br/><small>select and drag</small>"]
  tools -->|"every move: view sketch_shape"| draw["sketch::draw()<br/><small>shapes.cpp, suggest.cpp</small>"]
  tools -->|"last point: command draw_shape"| draw
  draw -->|"geometry, rules, sizes<br/>or the reason why not"| tools
  tools --> values["SketchValues<br/><small>the fields</small>"]
  tools --> glyphs["Marks of the rules"]
```

The view `sketch_shape` and the command `draw_shape` take the same arguments and run the same function. So what is shown before the last click is what that
click adds, its rules included, and a shape that cannot be is refused with the sentence that already stood below the fields.

**Where the fields go.** At one of the four corners of the pointer, the first one where they cover nothing that can be pressed: the checkbox at the top
left, the corner widget with its row of buttons, a panel over the view. If they would cover something at all four, `SketchValues` also tries the places at the
edges of what is in the way, and takes the free one nearest to the pointer. If the view is too small for a free place, they go where they cover least. They
always stay inside the view, and never lie under the pointer while there is another place (#163).

**Names and formulas.** The fields are [value fields](parameters.md#the-value-field). They take a formula, offer names, and ask for the value of a new one when Enter is pressed. The shape keeps
the formula for its dimension, so it follows the parameter. Only the number of sides of a polygon is a plain number.
While a question is open the points of the shape stay as they are.

**Fields that look like fields (R-SKT-053).** Each `SizeField` draws its own 1 px frame, in the theme's mid colour and in the highlight colour while it
has the focus, with its own label before it whose buddy it is. While nothing is typed its value stays selected, so the first digit replaces it. The last
line of the fields, under the reason line, says "Type a value · Tab for the next · Enter to place". `SketchTools` sends `typedShape()` when a shape is
placed with a typed value; `Settings::addTypedShape()` counts these in the member's profile up to `Settings::ENOUGH_TYPED` (3), and `sketch_part.cpp`
turns the line off with `SketchValues::setTeaching()` once three are counted, unless guided mode is on. Reset hints on the Learning page of Settings
sets the count back to 0.

**Stepping a count.** A size marked as a count (`Size::isCount`, with `least` and `most`: the polygon's sides, 3 to 64) gets small − and + buttons after
its field; they never take the focus. Up and Down step it too, both from the field and from the view while the tool draws. `SketchValues::stepCount()`
starts from the typed value, else from the one the pointer gives, keeps it within its limits and sends `stepped()`; the polygon tool keeps the count in
`m_sides` for the next polygon, until another sketch is opened, when it goes back to 6.

| File | What it does |
|---|---|
| `src/core/sketch/shapes.h` | `draw()`: the entities, rules and dimensions of each shape; what cannot be, with the reason |
| `src/core/sketch/suggest.h` | `Suggest`: the rules that the member most likely means |
| `src/core/sketch/regions.h` | `regions()`: the closed areas with their names, holes and areas, and where outlines cross themselves |
| `src/core/sketch/spline.h` | A spline from its points: its curve, its tangent at an end |
| `src/core/sketch/curves.h` | Lines, circles, arcs, ellipses and splines as one kind of curve: points, nearest point, intersections; also `full_turn`, the one whole turn that the offset, the trim and the solver use |
| `src/core/sketch/commands.h`, `views.h` | The commands `draw_shape`, `set_construction`, `drag_sketch` and the views `sketch_shape`, `sketch_state` |
| `src/shell/sketch_tools.h` | `SketchTools`: the active tool, its points, keys and hints |
| `src/shell/sketch_shape.h` | Which points and sizes each tool needs |
| `src/shell/sketch_values.h` | The fields beside the pointer |
| `src/shell/sketch_glyphs.h` | The signs of the rules |
| `src/shell/sketch_picks.h` | Selecting and dragging what is drawn, without a tool |
| `src/shell/sketch_geometry.h` | `SketchSight`: from a place in the view to a point of the sketch and back, for any camera; and `REACH`, the one reach that the tools, the edits and the picks share |

## Shapes

| Tool | Points | Sizes | What it adds |
|---|---|---|---|
| Line | From click to click | Length | One line, joined to the one before |
| Line, dragged from an end | The end, the new end | Radius | An arc tangent there |
| Arc | Start, on the way, end; or centre, start, end | Radius | One arc |
| Circle | Centre, on it | Diameter | One circle |
| Rectangle | Two corners, or centre and corner | Width, height | Four joined lines, two horizontal, two vertical; with a centre point and a symmetric rule when centred |
| Slot | Two centres, the width | Length over all, width | Two lines, two arcs, a construction centre line, both dimensions |
| Polygon | Centre, corner | Corner to corner, sides | 3 to 64 equal lines on a construction circle, and a record of the polygon; its sides and width change afterwards in the right panel ([A polygon after it is drawn](polygons.md)) |
| Ellipse | Centre, end of one axis, the other | Both full axes | One ellipse; the longer axis is the long one, whichever came first |
| Spline | Point after point | None | One spline and a `point` entity for each of its points; a double-click or Enter ends it, a click on its first point closes it |

- The JSON of a spline holds only the IDs of its points, in `points`. The points are entities of their own, so each takes rules and dimensions and is dragged
  like any other. Dragging the curve moves them all.
- The curve is a cubic one with the same curvature on both sides of each point. `spline.cpp` works it out again wherever it is needed; the view `sketch`
  also gives it as `outline`, a row of points.
- A spline that begins or ends within 3° of the line or arc it joins gets a tangent rule. Nothing is joined `on` a spline by itself.
- A typed size becomes a dimension. A size from the mouse does not, except for a slot, which always gets both. A rectangle that reaches across its face [is a slot too](dimensions.md#slots): its fields are its width and its distance from the nearest edge.
- "From the centre" in the corner of the view, beside the [ruler](sketches.md#the-rulers), or Ctrl, draws a rectangle from its centre and an arc from centre, start and end.
- Each shape is one command and one undo step; each line of a chain is one too.

## Rules that are added by themselves

`Suggest` tries one rule after the other on a copy of the sketch, in this order, and keeps those that hold:

1. Joins: each new point with an existing point, else the origin, else the middle of a line, else a curve within reach. The edges of the face the sketch lies on count too, after the sketch's own geometry: [What a sketch catches of the body](projected-edges.md#what-a-sketch-catches-of-the-body).
2. Horizontal or vertical, within 3°.
3. Tangent for an arc that goes on from a line or arc; parallel or square to the line it meets, only where 2 gave nothing.

A rule is kept only if it takes away a freedom, adds no conflict, and moves what was drawn by no more than the reach and the 3° allow. So no rule is added
twice or against the others. Geometry that was there before stays where it is when that is possible; when the last side closes an outline drawn by hand, it may
give way a little. Only what hangs together with the new shape is solved, so a large sketch does not slow the pointer.

The reach is 8 pixels, times the [interface scale](window.md#interface-scale). The view turns it into millimetres at the pointer. Positions do not scale.

- With Alt, nothing is added but the joins inside the shape and those of a chain.
- With a typed size, the end goes where the size puts it and is not pulled to a point.
- Where two curves are joined, the distance that PlaneGCS measures for a tangent is at its extreme and gives no direction to solve in. `gcs_rules.cpp` compares the directions at the joint instead.

## Regions

`regions()` cuts the curves where they meet and walks round the smallest areas. Construction geometry does not count; [projected edges](projected-edges.md) do. Ends must be within 1e-6 mm along x and y.
A name is made of the IDs of the entities around the area and stays the same when sizes change. An outline that crosses itself gives no region but the place and its two
entities; two separate outlines that cut each other give the areas between them. The view `sketch` gives `regions` and `crossings`. None of this needs the geometry kernel.

## In the middle of a shape

| What happens | What it does |
|---|---|
| Pan, Orbit, zoom, scroll, the view cube | The shape stays, and its points too. The next point is where the pointer is on the plane |
| Esc | One thing at a time: the typed value, the shape, the tool, the selection, the sketch |
| Enter | Accepts the shape at the pointer; ends a chain in which nothing is typed |
| Another tool | Drops what is not finished. Lines of a chain that are drawn stay |
| The same tool | Turns it off |
| Undo in a chain | Takes back its last line; the next one starts at the end that is left |
| A click on the chain's first point | Closes the outline and ends the chain |
| The sketch is seen from its side | Nothing is placed, and the hint bar says to turn the view |
| Finish sketch, another workspace | Drops what is not finished |

Alt and a press belong to the view when they become a drag, as [Navigation styles](viewport.md) say; a click with Alt places a point.

## Without a tool

A click selects the point or curve under the pointer, Shift adds to it, and a drag moves it within its rules as one undo step. Esc during the drag puts it back. What the rules
hold does not move, and the hint bar says so. Construction (X) turns the selected entities into dashed helpers and back.

A double-click on a spline adds a point there. Delete or Backspace takes selected points away from their splines, all or none, down to two. With anything else selected it only says to hold T. With a chosen [rule](sketch-rules.md#marks) it removes that one.

## Tests

| Test | What it checks |
|---|---|
| `SketchShapes.*` | Every shape: coordinates, rules, dimensions, areas, refusals (R-SKT-008, R-SKT-009) |
| `SketchSuggest.*` | Which rules are found, their order, none twice, the origin, closing an outline (R-SKT-010); a spline within 3° of a line becomes tangent to it, one 5° off does not (R-SKT-012 TC-8) |
| `sketch_spline.*` | Points, curvature, tangent ends, adding and removing points, closing, dividing an area (R-SKT-012) |
| `SketchRegions.*` | Holes, names, cuts, crossings, ends that nearly meet (R-SKT-011) |
| `sketch_commands.*` | The same through `hc_execute` and `hc_query`; undo; a large sketch |
| `viewport_drawing_test` | All of it in the window with clicks and keys: tools, fields, moving the view, undo, the reach at 200 %. Needs a graphics device, no display |
| `viewport_typing_test` | Frames, labels and the typing line of the fields, the count in the profile, Reset hints, guided mode; stepping the polygon's sides (R-SKT-053) |
| `screens_test`, `appearance_test` | SCR-SKETCH-01 while a rectangle is drawn, with a shape that cannot be, and with a crossing, at every scale and in every theme |

## Known limits

- **Tools:** [Text](decoration.md) and [Sketch pattern](sketch-patterns.md) have pages of their own. The drawing tools are not
  in the command search.
- **Deleting:** a shape goes away with Trim, when nothing crosses it. There is no Delete for selected shapes.
- The shape that an undo took away did not exist for the document, so its number may be given to the next one.
- A line that goes on from an arc gets no tangent rule.
- A region cannot be selected, only pointed at; no feature uses one yet (issue 29).
