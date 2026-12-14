---
id: TC-2
title: The original is kept once
verifies: [C3]
---

GoogleTest, core.

**Given** `bracket.hackcad` in format N−1.
**When** it is opened, changed and saved twice.
**Then** one copy exists, named with its old version number and byte-identical to the original, and the second save does not change it.

The formats are made up, because version 0 is the only one: the file is of version 0 and the current version is 2. Another old file of the same name is then saved over as well, and its original is kept as `bracket.v0-2.hackcad`.
