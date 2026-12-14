---
id: TC-3
title: Unknown data is kept
verifies: [C3]
---

GoogleTest, core.

**Given** a saved project to which `"futureFlag": true` is added in feature 2, `"futureList": [1,2]` at the top level, and an archive entry `future/data.bin` of 64 bytes.
**When** it is opened, feature 1 is changed, and it is saved.
**Then** both fields are present at the same places with the same values, and `future/data.bin` is byte-identical.
