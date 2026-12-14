---
id: TC-1
title: A sound part
verifies: [C1, C5]
---

GoogleTest.

**Given** a library file for an M3 socket head screw with sizes M3 × 8 and M3 × 10 and source ISO 4762, and a copy without a source.

**When** both are loaded and the second size is evaluated.

**Then** the screw is 10 mm long under the head; the sources read "ISO 4762" and "Source not stated".
