---
id: TC-6
title: A chain and a loop of 5000
verifies: [C1, C8, C9]
---

Framework: GoogleTest, `params_deep.a_long_chain_is_worked_out` and `params_deep.a_long_loop_is_named_in_short`, on a thread with a stack of 512 KB.

**Given** a project file with the parameters c0 to c4999, each the next one plus 1, and c4999 = 1; and one where c4999 = c0.

**When** each file is opened, and in the first c4999 is worked out again.

**Then** c0 is 5000 in the first and all 5000 follow, c4999 first and c0 last. In the second no parameter has a value, and the reason of c4999 names c0 to c9, "… 4989 more …", c4999 and c0.
