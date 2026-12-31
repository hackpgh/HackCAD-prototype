---
title: "Constraints and dimensions"
---
# Constraints and dimensions

## How HackCAD shows constraints

A constraint is a rule a sketch must keep: this line stays horizontal, these two circles stay the same size, this corner is 6 mm round. A dimension is a constraint with a number.

Members' biggest problem with FreeCAD is not knowing which rules exist, what is still free, and why a sketch suddenly refuses an edit. HackCAD answers those three questions on screen, all the time.

![A sketch showing free geometry with arrows, the status bar, the constraint list and a conflict card](img/constraints-shown.jpg)

### 1 · What's still free

Free geometry is blue; fully defined geometry is black. A sketch with any blue in it can still move.

Select a blue item and free-motion arrows show the directions it can still move. A rectangle with no position shows four-way arrows; one with only its width fixed shows an up-down arrow on its top edge.

The status bar counts what's missing in words, not numbers: `2 things free: height, position`. Click it to highlight them.

**Lock position** on the right-click menu pins a sketch to the origin or to projected geometry in one step. Most sketches only need that, plus the sizes you care about.

Blue isn't an error. A sketch can be used for a feature while partly free; HackCAD shows a small blue dot on the feature in the History bar as a reminder.

### 2 · Which rules exist

HackCAD adds obvious rules as you draw (auto constraints): a line drawn nearly flat becomes horizontal; a line ending on a point snaps to it. On a sketch that lies on a face, the corners and edges of the part count too, and the middles of its edges and the centres of its holes: the line ends exactly there and follows when the part changes. A faint glyph appears as each is added. Hold Alt while drawing to skip them.

Glyphs sit beside the geometry they belong to: — horizontal, | vertical, ⊥ perpendicular, = equal. Hover a glyph to highlight what it ties together; click it to select it; Delete removes it.

**Constraint list** in the right panel names every rule in plain words (Top edge is horizontal, Corners A are equal), grouped by the item you select. Each row has an eye to hide its glyph and a bin to remove it.

**Show all / Show dimensions / Show none** toggles in the hint bar stop busy sketches looking cluttered.

### 3 · Why an edit is refused

HackCAD never silently blocks. If a new rule disagrees with old ones, the items involved turn red and a card says what disagrees, in words: Width is 50, but the two halves are 30 + 30 = 60.

The card offers fixes, and nothing changes until you pick one: keep the new value (and remove the clashing rule), keep the old value, or make the new one a reference (shown, not enforced, in grey brackets).

Redundant rules (one that's already implied, such as a second horizontal on an already-horizontal line) are dropped automatically, with a brief note.

Dragging never breaks rules: geometry slides only where its rules allow, and a dimension being dragged shows its live value.

## Dimensions on the model, too

Shapr3D-style direct editing works alongside sketches. Click a face of a body and drag its arrow, or type a distance: HackCAD records it as a feature in the History bar and as a dimension you can make a parameter. You don't need to go back to the sketch to change a size.

## Geometric constraints

Geometric constraints set shape and relationships without a number. Select the items, then pick the constraint from the Constrain menu, or press Shift and its key (plain keys draw). Most are also added automatically as you draw.

![The Constrain menu listing the geometric constraints with their glyphs and keys](img/geometric-constraints.jpg)

| Constraint | Glyph | Key | Select | What it does |
|---|---|---|---|---|
| Coincident | ● | C | 2 points, or a point and a line | Joins them. Endpoints that touch while drawing get this automatically |
| Horizontal | — | H | A line, or 2 points | Makes it level with the sketch's X axis |
| Vertical | \| | V | A line, or 2 points | Makes it upright with the sketch's Y axis |
| Parallel | ∥ | P | 2 lines | Keeps them pointing the same way |
| Perpendicular | ⊥ | L | 2 lines | Keeps them at 90° |
| Tangent | ◠ | T | A line and an arc, or 2 arcs | Makes them meet smoothly, with no corner |
| Equal | = | E | 2 or more lines, arcs or circles | Same length or same radius. Items in one equal set share a letter: =A, =A, =A |
| Symmetric | ↔ | S | 2 points or items, then a line | Mirror images either side of the line |
| Midpoint | △ | M | A point and a line | Puts the point halfway along |
| Concentric | ◎ | O | 2 arcs or circles | Same centre |
| Collinear | ═ | — | 2 lines | On the same infinite line |
| On curve | • | — | A point and a curve | Keeps the point on it, free to slide along |
| Lock | 🔒 | K | A point or a whole sketch | Fixes it where it is. Lock position locks a sketch to the origin |
| Construction | ┄ | X | Any item | Turns it into a dashed helper line that guides other geometry but doesn't make a face |

Tip: if you can't remember a constraint's name, select the items and press Space. HackCAD lists only the constraints that make sense for that selection, most likely first.

## Dimensions

There is one Dimension tool (D). Click one or two items; HackCAD picks the dimension type from what you clicked and where you move the mouse, then you type a value or a parameter name.

![The Dimension tool showing the dimension types](img/dimensions.jpg)

| Dimension | Click | Move the mouse | Value means |
|---|---|---|---|
| Length | A line | Off to one side | Its true length |
| Horizontal distance | 2 points, or a line | Above or below | Distance along X only |
| Vertical distance | 2 points, or a line | Left or right | Distance along Y only |
| Distance | A point and a line, or 2 parallel lines | Between them | Shortest distance between them |
| Diameter | A circle | Anywhere | Ø across. Circles default to diameter |
| Radius | An arc, or a fillet in a sketch | Anywhere | R from the centre. Arcs default to radius. Right-click to switch R / Ø |
| Angle | 2 lines that meet (or would meet) | Into one of the four angles | The angle in that quadrant: moving the mouse picks inside, outside or either supplementary angle |
| Angle to axis | 1 line, then press A | Into the angle | The angle from horizontal |
| Arc length | An arc, then press L | Off the arc | Length along the curve |
| Offset | 2 curves made with Offset | Between them | Even distance between them |
| Count | A pattern | — | Number of copies (shown as × n) |

### Dimension states

| State | Looks like | Means |
|---|---|---|
| Driving | Black number | Sets the geometry. Change it and the sketch moves |
| Parameter | Purple name = value | Driving, with its value from a parameter |
| Formula | Purple = width / 2 | Driving, worked out from other values |
| Reference | Grey (42.5) | Measured only. Updates when geometry changes; can't be edited |
| Conflict | Red, with a card | Disagrees with other rules: pick a fix on the card |

### Feature values

Features have their own numbers in the right panel (an extrude's distance, a fillet's radius). They work like dimensions: any can be a parameter or formula, and dragging the arrow in the viewport changes them live.

## How dimensions are drawn

HackCAD draws dimensions the way a technical drawing does, in thin slate lines that stay quieter than the sketch itself:

| Dimension | Drawn as |
|---|---|
| Width, height, length | Outside the outline. Extension lines start just clear of the shape and run a little past a dimension line with an arrow at each end. Stacked dimensions step further out, so they never sit on top of each other or the shape |
| Radius | At the arc's centre: a small centre mark, thin dashed lines along the horizontal and vertical axes to where the arc meets the straight edges, and a leader from the centre through the arc to a label outside |
| Diameter | A leader through the centre to a label outside |
| Angle | An arc between the two lines with an arrow at each end; the label sits in the angle, clear of the lines |
| Equal corners or edges | Dimensioned once. The others show a small = A tag pointing back to that group |

A named value always shows its number too: `height = 105`, `r_corner = R12`, `bend_angle = 105°`. You never have to open the Parameters panel to know what a sketch measures.

### Guided or Standard style

The Dimensions switch at the bottom-left of the viewport picks how labels look. It's saved per user, not per project.

| Style | Labels | For |
|---|---|---|
| Guided (default) | Highlighted pills: purple name = value for parameters, group letters at arc centres, = A tags on equal corners | New members: makes each constraint and its source obvious |
| Standard | Plain drafting text: values only (105, R12), equal features counted (2X R30), no pills or letters. Names show in the Parameters panel and on hover | Experienced users, and anyone used to reading drawings |

Both styles use the same lines, arrows and placement; only the labels change. Drawings (PDF, DXF) always use Standard.

![Guided and Standard dimension styles side by side](img/dimension-styles.jpg)
