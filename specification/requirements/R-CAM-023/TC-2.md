---
id: TC-2
title: Any finding in any setup
verifies: [C2]
---

**Runner.** GoogleTest (core)

**Given** a two-setup job for each of the six kinds of finding, with the finding only in setup B.

**When** it is posted; the files of a job are always made for all its setups.

**Then** it is refused each time, and the finding and setup B are named.
