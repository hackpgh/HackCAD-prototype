---
id: TC-6
title: Lays out every placing
verifies: [C1, C9, C11]
---

**Runner.** GoogleTest (core)

**Given** a part from a sheet, laid out once, and a second drawn part.

**When** the first part is placed several times in Assembly and nothing else changes.

**Then** the old layout is out of date, the new one has a board for each placing, and the second part is named as not placed.
