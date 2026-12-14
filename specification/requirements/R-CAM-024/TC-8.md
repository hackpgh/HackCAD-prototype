---
id: TC-8
title: All or nothing
verifies: [C20]
---

**Runner.** GoogleTest (core)

**Given** a post of two files into a folder that becomes full after the first, and then into one that holds an older file of the same name.

**When** both are posted.

**Then** the first leaves no new file; the second asks first, and the old file is intact when the member cancels.
