---
id: TC-2
title: They follow, quietly
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** the same project with ten sheets.

**When** the part of the first sheet is changed, and a dimension is then dragged for 3 s.

**Then** the first picture shows the new part within 2 s; the others are not drawn again; no step on the window's thread that belongs to the pictures takes longer than 16 ms in an optimised build.
