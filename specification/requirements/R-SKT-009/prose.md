**Requirement.** A slot is drawn by clicking its two centres and then setting its width. It is two straight sides and two round ends around a centre line, and its length (overall) and width are dimensioned automatically. A polygon is drawn from its centre to a corner, with 3 to 64 sides (6 to begin with; the range and the starting number are assumed). Its sides always stay equal. An ellipse is drawn from its centre by dragging out the long axis and then the short one, and each axis can be typed as its full length. If the second axis comes out longer, it is the long one; nothing is refused for that.

A number of sides outside the range, or a slot shorter than it is wide, is refused with the reason beside the field.

**Rationale.** SRC-24 uses slots for bread openings, given as 30 × 6, and an ellipse for a window, given as 50 × 30. Both are full sizes, so the typed values are full sizes too.

**Verification.** Each tool's result is compared with its exact outline and its area.

- TC-1 (GoogleTest): Two bread slots.
- TC-2 (GoogleTest): A hexagon.
- TC-3 (Qt Test): The toaster window.
- TC-4 (Qt Test): Values out of range.
- TC-5 (GoogleTest): The second axis is longer.
