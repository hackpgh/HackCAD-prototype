---
id: TC-1
title: Samples are complete and current
verifies: [C1, C2]
---

**Given** a packaged release candidate on a machine with the network turned off.
**When** the core lists the built-in samples (GoogleTest on the packaged data).
**Then** there are nine, each with a name, a project type, a picture and a size under 20 MB, and each file's app version equals the package's version.
