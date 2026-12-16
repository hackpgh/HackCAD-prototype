---
id: TC-3
title: The old model stays until the new one is ready
verifies: [C6]
---

Qt Test `viewport_rebuild_test`.

**Given** a body is shown.

**When** one edit is made and its rebuild is held by the test.

**Then** the old model is still drawn and can be orbited; after the job ends the new one is drawn without an empty frame in between.
