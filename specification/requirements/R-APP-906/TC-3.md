---
id: TC-3
title: A stuck or broken step explains itself
verifies: [C3, C5, C8]
---

**Given** a test in which Create's action is disconnected, and one in which no rebuild happens after Create (Qt Test of the harness; the wait limit is shortened for the second, and the default of 30 s is checked).
**When** `acceptance.S7.01` runs on the first and a step that waits for a rebuild runs on the second.
**Then** the first fails with `S7 step 1`, the object name of the control, expected `Model workspace` and actual `Start screen`; the second fails after the limit, naming the event it waited for, the control after which it waited and the seconds it waited.
