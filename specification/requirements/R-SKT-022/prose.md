**Requirement.** Right-click a sketch or a shape and choose Lock position. The shape stays exactly where it is and can no longer drift; if it could still turn, that is fixed too. It is pinned to the sketch's origin, or to a point projected from the model if one is selected with it. Sizes are not touched, so a width that was free is still free.

This is one row in the rule list ("Position is locked to the origin") and one undo step. If the position is already settled, the command is grey and says "Already in place".

**Rationale.** SRC-18: "Most sketches only need that, plus the sizes you care about." One command replaces two position dimensions that a beginner would not think of.

**Verification.** A floating, sized rectangle is `defined` after one Lock position, and unchanged in place.

- TC-1 (GoogleTest): Defined in one step.
- TC-2 (GoogleTest): Sizes stay free.
- TC-3 (GoogleTest): To a projected hole.
- TC-4 (GoogleTest): A shape that can turn.
- TC-5 (Qt Test): Already in place.
