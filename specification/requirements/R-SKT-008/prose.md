**Requirement.** Lines are drawn from click to click and joined at their ends; a double-click or Esc stops. Dragging from the end of a line gives an arc that continues it smoothly. An arc can be drawn from three points or from centre, start and end; a circle from its centre and a point on it. A rectangle is drawn from two corners, or from the centre while Ctrl is held. It is four joined lines that stay level and upright, and a centred one stays centred.

While a shape is drawn, its sizes appear as fields. Typing replaces the mouse's value, and Tab moves to the next. A typed size becomes a dimension; a size set by the mouse stays free. A click that would give a shape of zero size makes nothing.

Any item can be turned into a dashed construction helper, which guides other geometry but makes no region. Each finished shape is one undo step.

**Rationale.** Typed sizes become dimensions because the member has said what the size must be. Sizes set by the mouse stay free, and are shown as free, so that the member decides which ones matter.

**Verification.** Scripted clicks and typed values give entities with the exact coordinates and constraints expected.

- TC-1 (Qt Test): A centred 42 × 42 rectangle.
- TC-2 (Qt Test): A chain of lines with a tangent arc.
- TC-3 (GoogleTest): Arc and circle.
- TC-4 (GoogleTest): No size, no shape.
- TC-5 (GoogleTest): Construction.
- TC-6 (GoogleTest): Undo takes back a whole shape.
