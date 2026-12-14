**Requirement.** A linked sketch may not depend on the place where it is used. Sketches that would make such a loop are grey for Linked in the Sketches panel, and hovering one says why: "This would make a loop: Sketch 4 is built from Plate". An independent copy is still possible. Moving a step in the history so that a link would loop is refused in the same way.

Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. One undo brings everything back.

**Rationale.** Guard rails from SRC-28. A loop has no right answer, so it is better greyed out beforehand than reported afterwards.

**Verification.** Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.

- TC-1 (Qt Test): Direct and through a chain.
- TC-2 (GoogleTest): Reordering.
- TC-3 (Qt Test): Delete a shared sketch.
