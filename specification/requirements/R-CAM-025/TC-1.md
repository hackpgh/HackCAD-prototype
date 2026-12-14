---
id: TC-1
title: Bad templates
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** templates with an unknown block, the place "{tool_lenght}", a start block with "G0 X0 Y0", one with "G20", and one with G91 and no G90.

**When** each is loaded.

**Then** each is invalid with its line number, and a profile that uses it is Not ready.
