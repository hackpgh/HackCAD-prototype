---
id: TC-3
title: A stuck or broken step explains itself
verifies: [C3, C5, C8]
---

**Given** a test build in which Create does nothing, and another in which the rebuild-finished event is never sent.
**When** `acceptance.S7.01` runs on the first and a step that waits for a rebuild runs on the second.
**Then** the first fails with `S7 step 1`, the object name of the control, expected `Model workspace` and actual `Start screen`; the second fails after 30 s naming the event it waited for.
