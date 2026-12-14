---
id: TC-2
title: Not across parts
verifies: [C4]
---

Framework: GoogleTest.

**Given** rib_t = 2 in Back only.

**When** rib_t is used in Front, and in a project parameter.

**Then** both are refused with "rib_t belongs to the part Back. Move it to the project to use it here."
