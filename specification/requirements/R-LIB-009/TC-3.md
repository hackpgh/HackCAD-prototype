---
id: TC-3
title: Refusals
verifies: [C4, C6, C7]
---

Qt Test.

**Given** a size with units_h = 0 that does not build; a name taken by another owner; a space folder without write access.

**When** publishing is tried in each case.

**Then** Publish is off and the row red; the name is refused; My library is offered; the project's revision has not changed.
