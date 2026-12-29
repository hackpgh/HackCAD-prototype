---
id: TC-5
title: The depth per pass stays within the published one
verifies: [C12, C13, C14]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** a bit with a published depth per pass of 3 mm, and one without any.

**When** the numbers of Gentle, Normal and Fast are worked out for a cut 9 mm deep.

**Then** Gentle cuts 2.1 mm at once in 5 passes, Normal and Fast cut 3 mm in 3 passes; the bit without a published depth has none and the panel asks for one; the panel says that nobody has cut with the numbers yet.
