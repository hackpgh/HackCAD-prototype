---
id: TC-9
title: What changes a setup before is noticed
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a job with a facing in the first setup and an outline in the second, whose paths are made.

**When** the depth of the facing changes, it is switched off, it or its setup is deleted, or the setups change places.

**Then** the key of the job changes, the paths of the later setup are made again for the new blank, and the message names what has to be cut now.
