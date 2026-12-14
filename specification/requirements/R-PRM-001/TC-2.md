---
id: TC-2
title: Names
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a project with the parameter wall.

**When** the names boss_h, r2, 2wide, top-h, mm, yes, Wall and a name of 65 letters are tried.

**Then** the first two are accepted and the other six refused, each with its reason.
