---
id: TC-7
title: Theirs would break something
verifies: [C12]
---

Framework: GoogleTest.

**Given** a set with b = a * 2, and a target with b = 5 and a = b + 1.

**When** it is pasted with Use theirs.

**Then** it is refused, and the target is unchanged.
