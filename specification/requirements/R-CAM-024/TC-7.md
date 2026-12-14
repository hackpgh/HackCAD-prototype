---
id: TC-7
title: A faulty writer
verifies: [C18, C19]
---

**Runner.** GoogleTest (core)

**Given** a writer that is made to drop a minus sign, swap units, or leave out a retract.

**When** a clean job is posted with each fault.

**Then** no file is written, and the report names the line that differs.
