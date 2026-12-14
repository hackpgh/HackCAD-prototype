---
id: TC-1
title: A log replays to the same document
verifies: [C1, C2]
---

GoogleTest, core.

**Given** an empty document, and the commands: create part "Box"; add an extrude feature 40 × 20 × 10 mm; rename the part to "Base"; set the extrude distance to 12 mm.
**When** each is executed, the log is written to JSON, and the JSON is executed on a second empty document.
**Then** both documents serialise to identical text, the log has exactly 4 entries, and each entry has `schema` 1, a `type`, `args` and a unique `id`.
