---
id: TC-2
title: Repository from configuration
verifies: [C2]
---

Against a fake server.

**Given** the configured repository `example/tools`.
**When** a report is sent.
**Then** the request goes to `/repos/example/tools/issues`.
