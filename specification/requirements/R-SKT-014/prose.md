**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. What ends on the line is used by both sides, so half an outline and its image close. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A grid has at most 1000 places in all, and the copies of a pattern are at most 10 000 shapes together. A circular pattern spreads its copies evenly over the given angle, a full circle to start with.

Copies follow the original and are not free on their own: when the original is fully defined, the whole sketch can be. The pattern shows its count as "× 4", and the count and spacing can be parameters. Break link makes one copy independent.

A copy can be used like any other shape: it bounds regions, can be measured and can be named by a rule. It follows its original only, so a rule or a drag never pulls it, and what a rule ties to it moves along. When the count changes, the copies that remain keep their IDs. When an original is removed, its copies go too. Text and copies cannot be repeated.

**Rationale.** The router table's second T-track slot (SRC-20 step 6) is a mirror, and the sketch must turn black after it. That only works when copies add no freedom.

**Verification.** The original is edited and the copies' coordinates are compared with the exact reflection or step.

- TC-1 (GoogleTest): The second slot.
- TC-2 (GoogleTest): A grid of holes.
- TC-3 (GoogleTest): A bolt circle.
- TC-4 (Qt Test): Count from a parameter.
- TC-5 (GoogleTest): Break one link.
- TC-6 (GoogleTest): Half an outline.
