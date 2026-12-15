**Requirement.** Lines are drawn from click to click and joined at their ends; a double-click, Esc or Enter stops, and so does a click on the first point, which closes the outline. Dragging from the end of a line gives an arc that continues it smoothly. An arc can be drawn from three points or from centre, start and end; a circle from its centre and a point on it. A rectangle is drawn from two corners, or from the centre while Ctrl is held or "From the centre" is ticked. It is four joined lines that stay level and upright, and a centred one stays centred.

While a shape is drawn, its sizes appear as fields. Typing replaces the mouse's value, and Tab moves to the next. A typed size becomes a dimension; a size set by the mouse stays free. A click that would give a shape of zero size makes nothing.

Any item can be turned into a dashed construction helper, which guides other geometry but makes no region. Each finished shape is one undo step; in a chain, each line is one.

The view can be moved, turned and zoomed in the middle of a shape, also with Pan and Orbit, and the shape is still there. Choosing another tool drops only what is not finished. After an undo in the middle of a chain the next line starts at the end that is left. When the sketch is seen from its side, a click would land far away, so nothing is placed and the hint bar says to turn the view.

**Rationale.** Typed sizes become dimensions because the member has said what the size must be. Sizes set by the mouse stay free, and are shown as free, so that the member decides which ones matter.

**Verification.** Scripted clicks and typed values give entities with the exact coordinates and constraints expected.

- TC-1 (Qt Test): A centred 42 × 42 rectangle.
- TC-2 (Qt Test): A chain of lines with a tangent arc.
- TC-3 (GoogleTest): Arc and circle.
- TC-4 (GoogleTest): No size, no shape.
- TC-5 (GoogleTest): Construction.
- TC-6 (GoogleTest): Undo takes back a whole shape.
- TC-7 (Qt Test): Moving the view in the middle of a shape.
- TC-8 (Qt Test): Keys and other tools in the middle of a shape.
- TC-9 (Qt Test): Undo in the middle of a chain.
- TC-10 (Qt Test): Closing a chain.
- TC-11 (Qt Test): A slot whose centres are placed with a drag.
- TC-12 (Qt Test): A sketch seen from its side.
