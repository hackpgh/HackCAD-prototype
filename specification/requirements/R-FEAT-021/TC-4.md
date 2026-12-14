---
id: TC-4
title: Move, change and refuse
verifies: [C7, C8]
---

GoogleTest and Qt Test.

**Given** the split of TC-2 with two pins, one of them dragged by 5 mm.

**When** the plane moves to X 30; the number becomes 3; the plane moves to X 95; on a 6 mm thick plate pins of Ø4 are asked for.

**Then** both halves follow and the dragged pin keeps its place in the outline; at X 95 the reason is "The plane does not cross this body"; on the thin plate each pin without room is named.
