**Requirement.** After each solve the solver reports how much can still move: for the whole sketch as a number, and for each item whether it is free and in which directions. A free point counts 2, a line 4, a circle 3, an arc 5 and an ellipse 5. Each rule takes some away. A sketch is `free`, `defined` (nothing can move) or in `conflict`.

Geometry projected from other parts follows its source, so it is never counted as free. Turning a line into a construction line changes nothing about its freedom.

**Rationale.** The colours, the arrows and the sentence in the status bar all come from this one report, so they cannot contradict each other. Members see words, not this number.

**Verification.** The reported count matches the count worked out by hand for each fixture.

- TC-1 (GoogleTest): Counts for single entities.
- TC-2 (GoogleTest): A rectangle loses freedom step by step.
- TC-3 (GoogleTest): Directions of motion.
- TC-4 (GoogleTest): Projected and construction geometry.
