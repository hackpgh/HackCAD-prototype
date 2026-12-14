---
id: TC-3
title: The old model stays until the new one is ready
verifies: [C6]
---

Qt Test.

**Given** the part of TC-1 is shown.

**When** one edit is made and the viewport is inspected 50 ms later.

**Then** the old model is still drawn and can be orbited; after the job ends the new one is drawn without an empty frame in between.
