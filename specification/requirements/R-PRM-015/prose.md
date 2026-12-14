**Requirement.** Click a row and the model moves to that variant's sizes, within 400 ms, or at once with reduced motion. This sets the parameters and is one undo step. The row that matches the model is highlighted. If a value is then changed by hand, no row is.

Every row has a small picture of its variant, in the same three-quarter view as the history. Show all puts all variants next to each other in the viewport with their names, at least a tenth of the widest one apart. Each row gets a green tick, or a red warning with the reason, such as "Divider 2 runs into a magnet hole". One that fails does not hold up the others. All of this is worked out in the background.

The time, the picture size and the spacing are assumed.

**Rationale.** SRC-25 step 13: "a size that works at 2 × 1 might fail at 3 × 2". Seeing them all before printing is the point of the table. UF-69 asks for the pictures and the movement.

**Verification.** The four bins are clicked and shown together, one of them made to fail, and the states are read.

- TC-1 (Qt Test): Click a row.
- TC-2 (Qt Test): Pictures and movement.
- TC-3 (Qt Test): Show all.
- TC-4 (Qt Test): One that fails.
- TC-5 (GoogleTest): Only what changed.
