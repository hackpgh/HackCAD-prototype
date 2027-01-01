**Requirement.** A linked sketch may not depend on the place where it is used. Sketches that would make such a loop are grey for Linked in the Sketches panel, and hovering one says why: "This would make a loop: Sketch 4 is built from Extrude 1 in Plate". An independent copy is still possible. Moving a step in the history so that a link would loop is refused in the same way.

Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. What the source's own part has built from the sketch goes with it, and the question names that too. One undo brings everything back. The question also comes when the sketch goes together with something else: with its part, or, for an interface sketch, with its joint or one of the two parts of it in the assembly. Then it says, for example, "3 parts link to a sketch that is deleted with Plate", and names the sketch.

**Rationale.** Guard rails from SRC-28. A loop has no right answer, so it is better greyed out beforehand than reported afterwards.

**Verification.** Direct and indirect loops are tried and refused, and a shared sketch is deleted without changing the parts that used it.

- TC-1 (Qt Test): Direct and through a chain.
- TC-2 (GoogleTest): Reordering.
- TC-3 (Qt Test): Delete a shared sketch.
