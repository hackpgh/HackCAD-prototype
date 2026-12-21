**Requirement.** Along the bottom and left edges of an open sketch, small labels give the coordinate of the grid lines in the sketch's own axes, in the project's units, counted from the sketch's origin. They follow zoom and pan. They are spread so that they never touch: at most one label to 48 px of line, and wide labels such as 1 31/32 in are given more room. The line through the origin is always labelled, so zero is always found.

**Rationale.** A grid says how far apart things are but not what the lines are worth (SRC-43). The labels let a maker read a size or a place without dimensioning it, and are kept small and plain so that they do not take the view from the drawing.

**Verification.** The labels are read at many zooms, units, planes and looks.

- TC-1 (Qt Test): Values and units on each plane.
- TC-2 (Qt Test): Spacing at every zoom.
- TC-3 (Qt Test): The looks, the scale and picking.
