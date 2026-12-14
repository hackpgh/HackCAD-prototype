---
id: TC-2
title: The original is kept once
verifies: [C3]
---

GoogleTest, core.

**Given** `bracket.hackcad` in format N−1.
**When** it is opened, changed and saved twice.
**Then** one copy exists, named with its old version number and byte-identical to the original, and the second save does not change it.
