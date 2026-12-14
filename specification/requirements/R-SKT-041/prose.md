**Requirement.** A reference shows another sketch's lines in violet dashes labelled REF. No other line uses that violet. New geometry snaps to it and can be constrained and dimensioned to it. When the other sketch changes, the reference changes and what was constrained to it follows.

A reference is never part of the sketch. It cannot be dragged by its points, closes no region and appears in no export. It comes in where the other sketch really lies, seen square to the open one, and can be moved, turned in 90° steps or mirrored.

Copy into sketch turns it, or just the selected lines, into ordinary lines. It can also be hidden, which changes nothing else, or removed, in which case the lines that depended on it stay where they are and are free again. A reference that would depend on itself is refused with the reason.

**Rationale.** SRC-16's example is a display that must sit under the case's screen window. The board must follow the case, yet the window must not be cut into the board.

**Verification.** A board sketch is lined up with a case's opening; the case is changed, and the regions and the export are checked.

- TC-1 (GoogleTest): Centre a display under the window.
- TC-2 (GoogleTest): Never part of it.
- TC-3 (GoogleTest): Copy into sketch.
- TC-4 (GoogleTest): Hide, remove, move.
- TC-5 (GoogleTest): No loops.
