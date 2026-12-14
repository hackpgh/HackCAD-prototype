---
id: TC-2
title: A lost source
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** an instance of a linked file that has been deleted, with a fixed joint.

**When** the project is opened.

**Then** the instance is marked missing at its place, its joint is kept, and the rest of the assembly can be used.
