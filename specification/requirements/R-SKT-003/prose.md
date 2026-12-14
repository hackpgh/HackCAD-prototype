**Requirement.** When a point is dragged, the geometry follows as far as its rules allow and no further. A fully defined shape does not move. Dragging never breaks a rule, never turns an arc inside out and never produces a broken shape, as long as each step of the mouse is at most 5 mm (an assumed limit). A whole drag, from press to release, is one undo step.

**Rationale.** SRC-18 promises that "dragging never breaks rules: geometry slides only where its rules allow". The randomised test is the one SRC-15 asks for ("randomised drags stay stable").

**Verification.** Ten thousand random drags over the fixture sketches end with all rules met, finite coordinates and unchanged orientations.

- TC-1 (GoogleTest): A point on a line slides along it.
- TC-2 (GoogleTest): A defined rectangle stays.
- TC-3 (GoogleTest): Randomised drags stay stable.
- TC-4 (GoogleTest): One drag is one undo.
