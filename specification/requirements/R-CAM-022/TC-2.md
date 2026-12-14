---
id: TC-2
title: Three weak grips
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a face with 30% contact, a flange 4 mm thick, and an as-cast face 0.8 mm out of flat.

**When** each is checked.

**Then** each is warned about with its own cause and the values 30%, 4 mm and 0.8 mm.
