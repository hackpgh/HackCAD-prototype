---
id: TC-3
title: Checks use the real shape
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a folded sub-assembly with a 3 mm hole that a pin goes through.

**When** interference is checked and STEP is exported.

**Then** no overlap is reported, and the hole is in the file.
