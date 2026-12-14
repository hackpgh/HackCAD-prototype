---
id: TC-4
title: Never silently incomplete
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a body with broken geometry among five.

**When** the check is run, and then a part is moved.

**Then** the result reads 4 checked and 1 not checked with its name, and then "out of date".
