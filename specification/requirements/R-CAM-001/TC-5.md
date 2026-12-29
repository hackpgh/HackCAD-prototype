---
id: TC-5
title: A job knows its bits without the library
verifies: [C10]
---

**Runner.** GoogleTest (core)

**Given** an operation with a bit from the library.

**When** the library no longer has the bit.

**Then** the job still has its number and all of its data, once for all operations that use it.
