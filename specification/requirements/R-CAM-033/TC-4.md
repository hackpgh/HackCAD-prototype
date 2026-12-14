---
id: TC-4
title: The library can be replaced
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a stand-in for the cutter library that returns known positions.

**When** the operation is made.

**Then** the path uses those positions, and no type of the library appears outside its interface.
