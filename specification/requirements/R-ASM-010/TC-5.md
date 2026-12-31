---
id: TC-5
title: One number in every list
verifies: [C10]
---

**Runner.** GoogleTest (core)

**Given** random projects with parts placed several times, also mirrored, patterned and in sub-assemblies, and some parts not placed.

**When** the parts list, the cut list, the lumber order, the sheet layout and the plan set are worked out.

**Then** every part has the same quantity in all of them, and each names the same parts as not placed; with nothing placed, each part counts once.
