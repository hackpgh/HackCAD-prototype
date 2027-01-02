**Requirement.** A reference shows another sketch's lines in violet dashes labelled REF. No other line uses that violet. New geometry snaps to it and can be constrained and dimensioned to it. When the other sketch changes, the reference changes and what was constrained to it follows.

A reference is never part of the sketch. It cannot be dragged by its points, closes no region and appears in no export. It comes in where the other sketch really lies, seen square to the open one, and can be moved, turned in 90° steps or mirrored.

Copy into sketch turns it, or just the selected lines, into ordinary lines. It can also be hidden, which changes nothing else, or removed, in which case the lines that depended on it stay where they are and are free again. A reference that would depend on itself is refused with the reason.

**As built.** The open sketch keeps a copy of the reference's geometry under IDs of its own, and every rebuild brings that copy in line with the source before the sketch is solved. That is why rules on it survive, and why a reference whose source is deleted keeps its lines: it is marked "source lost" and follows again if the source comes back.

- The reference turns and mirrors about the centre of its own outline. A move is a shift from where the source lies, so a moved reference still follows its source. It is brought in line too when the face under either of the two sketches moves.
- Where the two sketches are not parallel, a circle is seen as an ellipse, an arc as a spline through 17 points, and what is seen edge-on as a line.
- Move is done with the pointer. There are no number fields for it; a dimension from the reference to a shape places the shape, not the reference.
- Copy into sketch turns the lines into ordinary ones in place. They keep their IDs and rules and are locked where they are, until the lock is removed.
- A placed copy of a sketch leaves the source's references out.

**Rationale.** SRC-16's example is a display that must sit under the case's screen window. The board must follow the case, yet the window must not be cut into the board.

**Verification.** A board sketch is lined up with a case's opening; the case is changed, and the regions and the export are checked.

- TC-1 (GoogleTest): Centre a display under the window.
- TC-2 (GoogleTest): Never part of it.
- TC-3 (GoogleTest): Copy into sketch.
- TC-4 (GoogleTest): Hide, remove, move.
- TC-5 (GoogleTest): No loops.
- TC-6 (GoogleTest): The source is deleted.
- TC-7 (Qt Test): The list of references.
- TC-8 (GoogleTest): A plane moves below a reference.
