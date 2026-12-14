---
id: TC-2
title: Loops
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** b = a - 1, a = 5; and c1 to c5, where each uses the next and c5 = 1.

**When** a is set to b + 1, then a to a + 1, then c5 to c1.

**Then** the refusals name "a → b → a", "a → a" and "c5 → c1 → c2 → c3 → c4 → c5", and all values are as before.
